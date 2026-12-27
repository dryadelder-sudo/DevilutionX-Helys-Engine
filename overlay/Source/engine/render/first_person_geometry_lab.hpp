#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <istream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "engine/render/first_person_scene.hpp"

namespace devilution::first_person {

inline constexpr std::array<uint32_t, 8> GeometryLabCounts {100000,500000,1000000,2796538,5000000,10000000,20000000,30000000};
inline constexpr uint32_t GeometryLabSustainedTriangleLimit = 2796538;
inline constexpr std::array<unsigned, 4> GeometryLabCaps {30,60,120,0};

// The active lab only benchmarks synthetic geometry or the existing native world.
inline GeometryLabScene MakeNativeGeometryLabScene(std::shared_ptr<const LabGeometry> geometry,
    uint32_t triangles, unsigned cap, bool raw, bool frustum, bool sustained, int thermal)
{
    GeometryLabScene scene;
    scene.geometry=std::move(geometry);
    scene.triangles=triangles;
    scene.cap=cap;
    scene.raw=raw;
    scene.frustum=frustum;
    scene.active=true;
    scene.sustained=sustained;
    scene.thermal=thermal;
    // Legacy Clay/replacement fields intentionally remain false.
    return scene;
}

struct LabVertex {
    float x,y,z;
    uint32_t normal=0;
};
struct LabCluster {
    uint32_t first,count,color;
    std::array<float,3> low,high;
    uint32_t object=0;
};
struct LabGeometry {
    static constexpr uint32_t ClayVertices=1894320, ClayTriangles=2796538;
    static constexpr uint32_t ClusterLimit=16384;
    static constexpr uint32_t SyntheticTriangles=100000;
    static constexpr uint32_t Magic=0x33384547, ClayObjects=440;
    std::array<std::array<float,3>,7> materials{};
    // Object categories: ground, building, tree, rock, other.
    std::array<uint32_t,ClayObjects> categories{}, replacementKeys{};
    std::vector<LabVertex> vertices;
    std::vector<uint32_t> indices;
    std::vector<LabCluster> clusters;

    void Cluster(uint32_t first, uint32_t count, uint32_t color, uint32_t object=0)
    {
        if (count==0 || count%3 || first>indices.size() || count>indices.size()-first || color>=7
            || clusters.size()>=ClusterLimit)
            throw std::runtime_error("Geometry Lab invalid cluster");
        const auto bounds = [](const LabVertex &v) { return std::array<float,3>{v.x,v.y,v.z}; };
        auto low=bounds(vertices.at(indices[first])),high=low;
        for (size_t i=first;i<size_t(first)+count;++i) {
            const auto v=bounds(vertices.at(indices[i]));
            for (size_t axis=0;axis<3;++axis) {
                if (!std::isfinite(v[axis]) || std::abs(v[axis])>10000)
                    throw std::runtime_error("Geometry Lab invalid coordinate");
                low[axis]=std::min(low[axis],v[axis]);
                high[axis]=std::max(high[axis],v[axis]);
            }
        }
        clusters.push_back({first,count,color,low,high,object});
    }

    static std::shared_ptr<const LabGeometry> ReadClay(std::istream &input)
    {
        static_assert(sizeof(LabVertex)==16);
        const auto read=[&](void *out, size_t bytes) {
            if (!input.read(static_cast<char *>(out), std::streamsize(bytes)))
                throw std::runtime_error("Geometry Lab truncated pack");
        };
        std::array<uint32_t,4> header{};
        read(header.data(),sizeof(header));
        if (header[0]!=Magic || header[1]!=ClayVertices || header[2]!=ClayTriangles*3
            || header[3]==0 || header[3]>ClusterLimit)
            throw std::runtime_error("Geometry Lab incompatible pack");
        auto result=std::make_shared<LabGeometry>();
        read(result->materials.data(),sizeof(result->materials));
        for (const auto &color:result->materials)
            for (float channel:color)
                if (!std::isfinite(channel) || channel<0 || channel>1)
                    throw std::runtime_error("Invalid Clay material");
        for (size_t i=0;i<ClayObjects;++i) {
            std::array<uint32_t,2> item{};
            read(item.data(),sizeof(item));
            if (item[0]>=5 || (item[1]!=0 && item[0]!=1))
                throw std::runtime_error("Invalid Clay object");
            result->categories[i]=item[0];
            result->replacementKeys[i]=item[1];
        }
        result->vertices.resize(header[1]);
        result->indices.resize(header[2]);
        read(result->vertices.data(),result->vertices.size()*sizeof(LabVertex));
        read(result->indices.data(),result->indices.size()*sizeof(uint32_t));
        uint32_t first=0;
        std::array<bool,ClayObjects> covered{};
        for (uint32_t i=0;i<header[3];++i) {
            std::array<uint32_t,3> range{};
            read(range.data(),sizeof(range));
            if (range[2]>=ClayObjects) throw std::runtime_error("Invalid Clay object index");
            covered[range[2]]=true;
            result->Cluster(first,range[0],range[1],range[2]);
            first+=range[0];
        }
        if (!std::all_of(covered.begin(),covered.end(),[](bool covered){return covered;}))
            throw std::runtime_error("Incomplete Clay object list");
        if (first!=header[2] || input.peek()!=std::char_traits<char>::eof())
            throw std::runtime_error("Geometry Lab invalid pack size");
        return result;
    }

    static std::shared_ptr<const LabGeometry> Synthetic()
    {
        auto result=std::make_shared<LabGeometry>();
        result->vertices.reserve(SyntheticTriangles*3);
        result->indices.reserve(SyntheticTriangles*3);
        for (uint32_t i=0;i<SyntheticTriangles;++i) {
            const float x=-.94f+1.88f*float(i%400)/400;
            const float y=-.92f+1.80f*float(i/400)/250;
            const float depth=.2f+float(i%31)*.018f;
            for (const LabVertex vertex : {LabVertex{x,y,depth}, {x+.004f,y,depth}, {x,y+.006f,depth}}) {
                result->indices.push_back(uint32_t(result->vertices.size()));
                result->vertices.push_back(vertex);
            }
        }
        result->Cluster(0,SyntheticTriangles*3,0);
        return result;
    }
};

inline bool LabClusterVisible(const LabCluster &cluster, const SceneView &view)
{
    const auto forward=Forward(view.yaw), right=Right(view.yaw);
    unsigned outside=63;
    for (unsigned i=0;i<8;++i) {
        const double x=(i&1?cluster.high:cluster.low)[0];
        const double y=(i&2?cluster.high:cluster.low)[1];
        const double z=(i&4?cluster.high:cluster.low)[2];
        const Vec2 delta{x-view.camera.x,y-view.camera.y};
        const double f=delta.x*forward.x+delta.y*forward.y;
        const auto basis=PerspectiveBasis::FromSlope(view.perspectivePitch?view.pitch:0.);
        const auto down=view.eyeHeight-z;
        const double d=basis.Depth(f,down);
        const double h=2*view.focal/view.width*(delta.x*right.x+delta.y*right.y);
        const double v=(2*(view.horizon-(view.perspectivePitch?view.pitch*view.focal:0.))/view.height-1)*d+2*view.focal/view.height*basis.Down(f,down);
        const double margin=.001*(1+std::abs(d)+std::abs(h)+std::abs(v));
        const unsigned mask=unsigned(d<.04-margin) | unsigned(d>view.farPlane+margin)*2
            | unsigned(h < -d-margin)*4 | unsigned(h > d+margin)*8
            | unsigned(v < -d-margin)*16 | unsigned(v > d+margin)*32;
        outside &= mask;
    }
    return outside==0;
}
} // namespace devilution::first_person
