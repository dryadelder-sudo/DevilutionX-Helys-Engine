#version 450
layout(set=0,binding=0,std430) readonly buffer IndexedData { uint words[]; } data;
layout(location=0) in vec2 uv;
layout(location=1) flat in uvec4 meta; // image, fallback or sprite TRN, kind, flags
layout(location=2) flat in int light;
layout(location=3) in vec3 worldPosition;
layout(location=0) out vec4 outputColor;

uint sampleIndex(uint id,vec2 coord,bool repeatUv) {
    uint r=data.words[1]+id*3u;
    uvec2 size=uvec2(data.words[r+1u],data.words[r+2u]);
    vec2 st=repeatUv?fract(coord):clamp(coord,vec2(0),vec2(1));
    uvec2 texel=min(uvec2(floor(st*vec2(size))),size-uvec2(1));
    uint i=texel.y*size.x+texel.x;
    return (data.words[data.words[r]+i/4u]>>((i%4u)*8u))&255u;
}
// Kayo's generic ordered-dither / mip selection adapted for the Helys
// packed 256 x 508 indexed atlas (no change to other textures or sprites).
uint sampleKayoMip(uint id,vec2 coord,float footprint,bool repeatUv) {
    uint r=data.words[1]+id*3u;
    int base=int(data.words[r+1u]);
    if(base<4||base>256||(base&(base-1))!=0||data.words[r+2u]!=uint(2*base-4))return sampleIndex(id,coord,repeatUv);
    int maxLevel=findMSB(base)-2;
    int level=footprint<1.5?0:int(clamp(floor(log2(footprint/1.5))+1.0,0.0,float(maxLevel)));
    int size=base>>level, offset=2*base-(2*base>>level);
    vec2 st=(repeatUv?fract(coord):coord)*float(size);
    if(footprint<1.0) {
        const int bayer[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
        ivec2 p=ivec2(gl_FragCoord.xy);
        st+=(vec2(bayer[((p.y+1)&3)*4+((p.x+2)&3)],bayer[((p.y+3)&3)*4+((p.x+1)&3)])+0.5)/16.0-0.5;
    }
    uvec2 t=repeatUv?uvec2(mod(floor(st),float(size))):uvec2(clamp(floor(st),vec2(0),vec2(size-1)));
    uint i=(uint(offset)+t.y)*uint(base)+t.x;
    return (data.words[data.words[r]+i/4u]>>((i%4u)*8u))&255u;
}
void emitColor(uint index,uint kind) {
    if(data.words[3]==3u) {
        outputColor=vec4(float(index)/255.0,0,0,1);
        return;
    }
    if(data.words[3]==1u) {
        // Keep native palette identity and fragment depth in the SDL bridge.
        uint depth=uint(round(clamp(gl_FragCoord.z,0.0,1.0)*65535.0));
        outputColor=vec4(float(index),float(depth&255u),float(depth>>8u),float(kind))/255.0;
        return;
    }
    uint rgb=data.words[4u+index];
    // Alpha carries the diagnostic surface class, not translucency. This
    // offscreen target has blending disabled; index zero is tested first.
    outputColor=vec4(float(rgb&255u),float((rgb>>8u)&255u),float((rgb>>16u)&255u),float(data.words[3]==2u?255u:kind))/255.0;
}
// The fixed light block precedes the material table in both buffer layouts.
const uint sourceHeader=6u,sourceGrid=16384u,sourceLampStride=128u,sourceLightWords=20486u;
uint sourceBase(){return data.words[1]-sourceLightWords;}
float gridLight(uint base,ivec2 p) {
    ivec2 size=ivec2(data.words[base],data.words[base+1u]);
    if(any(lessThan(p,ivec2(0)))||any(greaterThanEqual(p,size)))return float(data.words[base+2u]-1u);
    return float(data.words[base+sourceHeader+uint(p.y*size.x+p.x)]);
}
float lampPass(uint addr,int az,int el,float distance) {
    float hit=uintBitsToFloat(data.words[addr+8u+uint(min(el,4)*24+(az%24))]);
    return clamp((hit-distance+0.08)/0.12,0.0,1.0);
}
float lampTransmission(uint addr, vec3 delta) {
    float horizontal=length(delta.xy), distance=length(delta);
    vec2 normal=vec2(uintBitsToFloat(data.words[addr+5u]),uintBitsToFloat(data.words[addr+6u]));
    float cone=dot(normal,normal)<0.001||horizontal<0.000001?1.0:
        clamp(0.20+1.05*dot(normal,delta.xy)/horizontal,0.0,1.0);
    if(data.words[addr+7u]==0u||distance<0.000001)return cone;
    float az=horizontal<0.000001?0.0:atan(delta.y,delta.x)*(24.0/6.28318530718);
    if(az<0.0)az+=24.0;
    float el=clamp((atan(delta.z,max(horizontal,0.000001))/3.14159265359+0.5)*4.0,0.0,4.0);
    int ax=int(floor(az)),ey=int(floor(el));
    float u=fract(az),v=fract(el);
    return cone*mix(mix(lampPass(addr,ax,ey,distance),lampPass(addr,ax+1,ey,distance),u),
        mix(lampPass(addr,ax,ey+1,distance),lampPass(addr,ax+1,ey+1,distance),u),v);
}
float sourceDarkness(vec3 p) {
    uint base=sourceBase();
    float value=0.0;
    if(data.words[base+3u]!=0u) {
        value=3.0;
        ivec2 tile=ivec2(floor(p.xy)),size=ivec2(data.words[base],data.words[base+1u]);
        uint mask=0u;
        if(all(greaterThanEqual(tile,ivec2(0)))&&all(lessThan(tile,size)))
            mask=data.words[base+sourceHeader+uint(tile.y*size.x+tile.x)];
        while(mask!=0u) {
            uint i=uint(findLSB(mask));mask&=mask-1u;
            uint a=base+sourceHeader+sourceGrid+i*sourceLampStride;
            vec3 q=vec3(uintBitsToFloat(data.words[a]),uintBitsToFloat(data.words[a+1u]),uintBitsToFloat(data.words[a+2u]));
            float reach=uintBitsToFloat(data.words[a+4u]);
            vec3 delta=p-q;
            float t=clamp(1.0-dot(delta,delta)/max(reach*reach,0.0001),0.0,1.0);
            if(t>0.0)value-=uintBitsToFloat(data.words[a+3u])*t*t*lampTransmission(a,delta);
        }
        value=clamp(value,0.0,float(data.words[base+2u]-1u));
    } else {
        vec2 xy=p.xy-0.5;ivec2 tile=ivec2(floor(xy));vec2 f=fract(xy);
        value=mix(mix(gridLight(base,tile),gridLight(base,tile+ivec2(1,0)),f.x),
                  mix(gridLight(base,tile+ivec2(0,1)),gridLight(base,tile+ivec2(1,1)),f.x),f.y);
    }
    return value;
}
int sourceLevel(float value,int bias) {
    uint base=sourceBase();
    const int bayer[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
    ivec2 pix=ivec2(gl_FragCoord.xy);
    return int(clamp(floor(value+float(bias)+(float(bayer[(pix.y&3)*4+(pix.x&3)])+0.5)/16.0),0.0,float(data.words[base+2u]-1u)));
}
void main() {
    uint kind=meta.z,flags=meta.w;
    if((flags&256u)!=0u) {
        uvec2 size=uvec2(meta.y,meta.z);
        uvec2 texel=min(uvec2(floor(clamp(uv,vec2(0),vec2(1))*vec2(size))),size-uvec2(1));
        uint i=texel.y*size.x+texel.x;
        uint c=(data.words[meta.x+i/2u]>>((i%2u)*16u))&65535u;
        if(c==0u)discard;
        emitColor(c&255u,0u);
        return;
    }
    if((flags&512u)!=0u){emitColor(meta.x,0u);return;}
    if((flags&128u)!=0u) {
        if(gl_FragCoord.y>=float(light))discard;
        ivec2 pixel=ivec2(floor(uv));
        int grain=((pixel.x/2)*13+(pixel.y/2)*7)%11;
        uint shade=grain==0?2u:grain<4?1u:0u;
        uint rgba=data.words[meta.x+shade];
        if(data.words[3]==3u)emitColor(rgba&255u,0u);
        else outputColor=vec4(float(rgba&255u),float((rgba>>8u)&255u),float((rgba>>16u)&255u),255.0)/255.0;
        return;
    }
    if((flags&32u)!=0u) {
        if((flags&64u)!=0u&&gl_FragCoord.y>=float(light))discard;
        uvec2 size=uvec2(meta.y,meta.z);
        uvec2 texel=min(uvec2(floor(clamp(uv,vec2(0),vec2(1))*vec2(size))),size-uvec2(1));
        uint rgba=data.words[meta.x+texel.y*size.x+texel.x];
        if((rgba>>24u)==0u)discard;
        if(data.words[3]==3u)emitColor(rgba&255u,0u);
        else outputColor=vec4(float(rgba&255u),float((rgba>>8u)&255u),float((rgba>>16u)&255u),float(rgba>>24u))/255.0;
        return;
    }
    // In a full logical presentation target, world geometry must remain
    // inside its original viewport, including triangles crossing its bottom.
    if(data.words[3]>=2u&&gl_FragCoord.y>=float(data.words[2]))discard;
    if((flags&8192u)!=0u) {
        uint shade=uint(round(clamp(uv.x,0.0,1.0)*15.0));
        emitColor(data.words[meta.x+shade],kind);
        return;
    }
    if((flags&8u)!=0u){emitColor(meta.x,0u);return;}
    bool mesh=(flags&4u)!=0u;
    vec2 coord=uv;
    bool sourceLit=mesh&&(flags&16u)==0u&&(flags&65536u)!=0u;
    int bias=light;
    if(sourceLit&&(flags&524288u)!=0u) {
        float phase=uintBitsToFloat(data.words[sourceBase()+4u]);
        if(worldPosition.z<-.065+.018*sin(7.0*worldPosition.x+5.0*worldPosition.y+phase))bias+=2;
    }
    float sourceValue=sourceLit?sourceDarkness(worldPosition):3.0;
    int fragmentLight=sourceLit?sourceLevel(sourceValue,bias):light;
    uint image=meta.x;
    if(sourceLit&&(flags&131072u)!=0u) {
        uint count=data.words[meta.y];
        image=data.words[meta.y+1u+uint(clamp(fragmentLight,0,int(count)-1))];
        fragmentLight=0; // source rows already contain the complete lighting
    }
    if(sourceLit&&(flags&262144u)!=0u) {
        float phase=uintBitsToFloat(data.words[sourceBase()+4u]);
        coord+=vec2(.045*sin(worldPosition.y*2.7+phase)+.025*cos(worldPosition.x*3.1-phase),
                    .045*cos(worldPosition.x*2.3-phase)+.025*sin(worldPosition.y*3.3+phase));
    }
    // Evaluate derivatives in uniform control flow, before any transparency discard.
    float footprint=max(length(dFdx(coord)),length(dFdy(coord)));
    if((flags&32768u)!=0u)footprint*=float(data.words[data.words[1]+image*3u+1u]);
    uint index=(flags&32768u)!=0u?sampleKayoMip(image,coord,footprint,mesh):sampleIndex(image,coord,mesh);
    bool sprite=(flags&16u)!=0u;
    if(sprite) {
        if((flags&1024u)!=0u && (uint(gl_FragCoord.x)+2u*uint(gl_FragCoord.y))%3u!=0u)discard;
        if(index==0u)discard; // native transparency precedes TRN and lighting
        if(meta.y!=0xffffffffu)
            index=sampleIndex(meta.y,vec2((float(index)+0.5)/256.0,0.5),false);
    } else if(index==0u&&!(sourceLit&&(flags&131072u)!=0u)) {
        if(meta.y==0xffffffffu||(flags&131072u)!=0u)discard;
        index=sampleIndex(meta.y,coord,false); // terrain remains opaque even if fallback is zero
    }
    int levels=int(data.words[0]);
    int l=fragmentLight;
    if(!mesh&&!sprite) {
        float depth=1.0/gl_FragCoord.w;
        int side=(flags&1u)!=0u?1:0;
        l=light<0?levels-1:min(light,int(1.0+depth*.8))+side;
        if((flags&2u)!=0u)++l;
    }
    uint shaded=data.words[260u+uint(clamp(l,0,levels-1))*256u+index];
    // UV triangle-grid witness in direct indexed presentation. Debug palette
    // indices are packed in the high flag bytes; native alpha remains intact.
    if(sprite&&(flags&16384u)!=0u&&data.words[3]>=2u) {
        vec2 cell=fract(uv*8.0);
        float edge=min(min(cell.x,1.0-cell.x),min(cell.y,1.0-cell.y));
        edge=min(edge,abs(cell.x-cell.y)*0.70710678);
        emitColor(edge<0.075?(flags>>16u)&255u:(flags>>24u)&255u,kind);
        return;
    }
    if(sourceLit&&data.words[sourceBase()+3u]!=0u) {
        uint row=uint(clamp(floor(3.0-sourceValue+0.5),0.0,3.0));
        shaded=data.words[sourceBase()+sourceHeader+sourceGrid+24u*sourceLampStride+row*256u+shaded];
    }
    emitColor(shaded,kind);
}
