#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "engine/render/first_person_world.hpp"
#include "engine/render/first_person_kayo_filter.hpp"

namespace devilution::first_person {

struct SoftwareMeshView {
    Vec2 camera;
    double yaw;
    double eyeHeight;
    double horizon;
    double focal;
    int height;
    double pitchSlope=0;
};

// Existing perspective-correct CPU triangle rasterizer, lifted out of
// the game renderer. Pixel format / palette lighting remain injected.
// No SDL, global camera, native dungeon state or game objects here.
template<class SurfaceType, class ShadePixel>
inline void RasterizeWorldTriangle(const SurfaceType &out,
    std::vector<float> &depths, const SoftwareMeshView &view,
    const WorldTriangle &triangle, ShadePixel shade,
    const IndexedMaterialView* fallback=nullptr,const uint8_t* translation=nullptr,bool sprite=false,bool energy=false,bool kayoFiltered=false)
{
    auto vertices=triangle.vertices;
    const auto *texture=triangle.material.pixels;
    const int textureWidth=triangle.material.width;
    const int textureHeight=triangle.material.height;
    const int light=triangle.material.light;
    const auto* field=triangle.material.sourceLight;
    const bool repeatKayo=triangle.material.kayoFiltered;
const auto forward=Forward(view.yaw),rightAxis=Right(view.yaw);
    const auto basis=PerspectiveBasis::FromSlope(view.pitchSlope);
    const auto polygon = ClipNearPlane(vertices,view.camera,forward,.04,view.eyeHeight,view.pitchSlope);
	for (size_t fan = 1; fan + 1 < polygon.size(); ++fan) {
		vertices = { polygon[0], polygon[fan], polygon[fan + 1] };
		struct ScreenVertex { double x, y, reciprocal, u, v; };
		std::array<ScreenVertex, 3> screen;
		for (int i = 0; i < 3; ++i) {
			const auto d=vertices[i].position-view.camera;
            const double f=d.x*forward.x+d.y*forward.y,side=d.x*rightAxis.x+d.y*rightAxis.y;
            const double down=view.eyeHeight-vertices[i].height,depth=basis.Depth(f,down);
            screen[i]={out.w()*.5+view.focal*side/depth,
                view.horizon+view.focal*basis.Down(f,down)/depth,1/depth,vertices[i].u/depth,vertices[i].v/depth};
		}
		const auto edge = [](const ScreenVertex &a, const ScreenVertex &b, double x, double y) { return (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x); };
		const double area = edge(screen[0], screen[1], screen[2].x, screen[2].y);
		if (std::abs(area) < 0.001) continue;
		const int left = std::max(0, static_cast<int>(std::floor(std::min({ screen[0].x, screen[1].x, screen[2].x }))));
		const int right = std::min(out.w() - 1, static_cast<int>(std::ceil(std::max({ screen[0].x, screen[1].x, screen[2].x }))));
		const int top = std::max(0, static_cast<int>(std::floor(std::min({ screen[0].y, screen[1].y, screen[2].y }))));
		const int bottom = std::min(view.height - 1, static_cast<int>(std::ceil(std::max({ screen[0].y, screen[1].y, screen[2].y }))));
		for (int y = top; y <= bottom; ++y)
			for (int x = left; x <= right; ++x) {
				const double a = edge(screen[1], screen[2], x + 0.5, y + 0.5) / area;
				const double b = edge(screen[2], screen[0], x + 0.5, y + 0.5) / area;
				const double c = 1 - a - b;
				if (a < -0.00001 || b < -0.00001 || c < -0.00001) continue;
				const double reciprocal = a * screen[0].reciprocal + b * screen[1].reciprocal + c * screen[2].reciprocal;
				if (reciprocal <= 0) continue;
				const double depth = 1 / reciprocal;
				if (depth > FarPlane || depth > depths[y * out.w() + x] + 0.001) continue;
				double u = (a * screen[0].u + b * screen[1].u + c * screen[2].u) * depth;
				double v = (a * screen[0].v + b * screen[1].v + c * screen[2].v) * depth;
                int pixelLight=light;
                double sourceDarkness=3.;
                const uint8_t* pixelTexture=texture;
                if(field&&field->Valid()) {
                    const double wa=a*screen[0].reciprocal*depth,wb=b*screen[1].reciprocal*depth,wc=c*screen[2].reciprocal*depth;
                    const Vec2 world=vertices[0].position*wa+vertices[1].position*wb+vertices[2].position*wc;
                    const double z=vertices[0].height*wa+vertices[1].height*wb+vertices[2].height*wc;
                    sourceDarkness=field->Sample(world.x,world.y,z);
                    pixelLight=SourceLightLevel(sourceDarkness+light+(triangle.material.sourceShore?SourceShoreDarkness(world.x,world.y,z,field->phase):0.),field->levels,x,y);
                    if(triangle.material.sourceRowCount) {
                        pixelTexture=triangle.material.sourceRows[std::min(pixelLight,int(triangle.material.sourceRowCount)-1)];
                        pixelLight=0;
                    }
                    if(triangle.material.sourceLiquid) {const auto q=SourceLiquidUv({u,v},world,field->phase);u=q.x;v=q.y;}
                }
				const auto texel=[&](double t,int n){return sprite||fallback?std::clamp(Tile(t*n),0,n-1):(Tile(t*n)%n+n)%n;};
                const int sx=texel(u,textureWidth),sy=texel(v,textureHeight);
                uint8_t color=pixelTexture[sy*textureWidth+sx];
                if((kayoFiltered||repeatKayo)&&!sprite&&IsKayoMipAtlas(textureWidth,textureHeight)) {
                    // Perspective-correct neighboring UVs match the shader's footprint convention.
                    const auto neighbor=[&](double x1,double y1) {
                        const double aa=edge(screen[1],screen[2],x1,y1)/area;
                        const double bb=edge(screen[2],screen[0],x1,y1)/area,cc=1-aa-bb;
                        const double rr=aa*screen[0].reciprocal+bb*screen[1].reciprocal+cc*screen[2].reciprocal;
                        if(rr<=1e-12)return Vec2{u,v};
                        const Vec2 uv{(aa*screen[0].u+bb*screen[1].u+cc*screen[2].u)/rr,
                            (aa*screen[0].v+bb*screen[1].v+cc*screen[2].v)/rr};
                        if(field&&triangle.material.sourceLiquid) {
                            const Vec2 p=vertices[0].position*(aa*screen[0].reciprocal/rr)
                                +vertices[1].position*(bb*screen[1].reciprocal/rr)
                                +vertices[2].position*(cc*screen[2].reciprocal/rr);
                            return SourceLiquidUv(uv,p,field->phase);
                        }
                        return uv;
                    };
                    const auto dx=neighbor(x+1.5,y+.5),dy=neighbor(x+.5,y+1.5);
                    const double footprint=textureWidth*std::max(std::hypot(dx.x-u,dx.y-v),std::hypot(dy.x-u,dy.y-v));
                    color=SampleKayoMip(pixelTexture,u,v,footprint,x,y,textureWidth,repeatKayo);
                }
                if(!color&&fallback)color=fallback->pixels[texel(v,fallback->height)*fallback->width+texel(u,fallback->width)];
                else if(!color&&!(field&&triangle.material.sourceRowCount))continue;
                if(translation)color=translation[color];
                if(energy&&((x+y*2)%3)!=0)continue;
				out[{ x, y }] = field?field->Warm(shade(color,pixelLight),sourceDarkness):shade(color,pixelLight);
				depths[y * out.w() + x] = static_cast<float>(depth);
			}
	}
}
} // namespace devilution::first_person
