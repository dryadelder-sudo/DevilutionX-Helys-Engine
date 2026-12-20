#pragma once
// Bounded GLB 2.0 static mesh importer. No external files, network access,
// scripting, skinning or animation. Renderer-neutral, with injected PNG decoder.
#include "first_person_architecture_catalog.hpp"
#include <cctype>
#include <cstring>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <functional>

namespace devilution::first_person {
inline constexpr size_t CustomModelSlots=32, GlbMaxBytes=16U*1024U*1024U;
namespace glb {
struct Json {
    enum Type { Null, Number, String, Array, Object, Bool } type=Null;
    double num=0;
    std::string str;
    std::vector<Json> arr;
    std::map<std::string,Json> obj;
    const Json &get(const std::string &key) const {
        static const Json empty;
        const auto i=obj.find(key);return i==obj.end()?empty:i->second;
    }
    const Json &at(size_t i) const { if(type!=Array||i>=arr.size())throw std::runtime_error("GLB index");return arr[i]; }
    bool has(const std::string &key) const {return obj.count(key)!=0;}
    size_t index() const {
        if(type!=Number||num<0||num>4294967295.||std::floor(num)!=num)throw std::runtime_error("GLB integer");
        return size_t(num);
    }
    size_t index(const std::string &key,size_t def=0) const {return has(key)?get(key).index():def;}
    double number() const {if(type!=Number||!std::isfinite(num))throw std::runtime_error("GLB number");return num;}
};
struct JsonReader {
    const std::string &s;size_t p=0,tokens=0;
    void ws(){while(p<s.size()&&(s[p]==' '||s[p]=='\t'||s[p]=='\r'||s[p]=='\n'))++p;}
    char take(){if(p>=s.size())throw std::runtime_error("GLB JSON truncated");return s[p++];}
    std::string string(){
        if(take()!='"')throw std::runtime_error("GLB string");
        std::string r;
        for(;;){char c=take();if(c=='"')return r;if(uint8_t(c)<32)throw std::runtime_error("GLB string");
            if(c=='\\'){c=take();if(c=='u'){for(int i=0;i<4;++i)if(!std::isxdigit(static_cast<unsigned char>(take())))throw std::runtime_error("GLB unicode");r+='?';continue;}if(std::string("\"\\/bfnrt").find(c)==std::string::npos)throw std::runtime_error("GLB escape");}
            r+=c;if(r.size()>65536)throw std::runtime_error("GLB string limit");}
    }
    Json value(unsigned depth=0){
        if(depth>32||++tokens>100000)throw std::runtime_error("GLB JSON limit");
        ws();if(p==s.size())throw std::runtime_error("GLB JSON missing");
        Json j;char c=s[p];
        if(c=='{'||c=='['){++p;j.type=c=='{'?Json::Object:Json::Array;const char end=c=='{'?'}':']';ws();if(p<s.size()&&s[p]==end){++p;return j;}
            for(;;){ws();if(c=='{'){auto key=string();ws();if(take()!=':')throw std::runtime_error("GLB colon");auto val=value(depth+1);if(!j.obj.emplace(std::move(key),std::move(val)).second)throw std::runtime_error("GLB duplicate key");}else j.arr.push_back(value(depth+1));
                ws();char sep=take();if(sep==end)return j;if(sep!=',')throw std::runtime_error("GLB separator");}
        }
        if(c=='"'){j.type=Json::String;j.str=string();return j;}
        for(const auto *literal:{"null","true","false"}){const auto n=std::strlen(literal);if(s.compare(p,n,literal)==0){p+=n;j.type=*literal=='n'?Json::Null:Json::Bool;return j;}}
        const auto start=p;if(c=='-')++p;
        if(p>=s.size()||!std::isdigit(static_cast<unsigned char>(s[p])))throw std::runtime_error("GLB number");
        if(s[p]=='0')++p;else while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))++p;
        auto digits=[&](){auto q=p;while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))++p;if(q==p)throw std::runtime_error("GLB fraction");};
        if(p<s.size()&&s[p]=='.'){++p;digits();}
        if(p<s.size()&&(s[p]=='e'||s[p]=='E')){++p;if(p<s.size()&&(s[p]=='+'||s[p]=='-'))++p;digits();}
        if(p-start>80)throw std::runtime_error("GLB number limit");
        std::istringstream in(s.substr(start,p-start));in.imbue(std::locale::classic());in>>j.num;
        if(!in||!std::isfinite(j.num))throw std::runtime_error("GLB number range");
        j.type=Json::Number;return j;
    }
};
inline uint32_t U32(const uint8_t *p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
inline double Float(const uint8_t *p){const uint32_t bits=U32(p);float n;std::memcpy(&n,&bits,4);if(!std::isfinite(n))throw std::runtime_error("GLB nonfinite vertex");return n;}
using Matrix=std::array<double,16>;
inline Matrix Identity(){return {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};}
inline Matrix Multiply(Matrix a,Matrix b){Matrix m{};for(int c=0;c<4;++c)for(int r=0;r<4;++r)for(int k=0;k<4;++k)m[c*4+r]+=a[k*4+r]*b[c*4+k];return m;}
inline std::vector<double> Array(const Json &j,size_t count){if(j.type!=Json::Array||j.arr.size()!=count)throw std::runtime_error("GLB vector");std::vector<double> v;for(const auto &n:j.arr)v.push_back(n.number());return v;}
inline Matrix Local(const Json &node){
    Matrix m=Identity();
    if(node.has("matrix")){auto v=Array(node.get("matrix"),16);std::copy(v.begin(),v.end(),m.begin());}
    else {
        auto t=node.has("translation")?Array(node.get("translation"),3):std::vector<double>{0,0,0};
        auto s=node.has("scale")?Array(node.get("scale"),3):std::vector<double>{1,1,1};
        auto q=node.has("rotation")?Array(node.get("rotation"),4):std::vector<double>{0,0,0,1};
        auto x=q[0],y=q[1],z=q[2],w=q[3];
        double n=std::sqrt(x*x+y*y+z*z+w*w);if(!(n>.00001&&n<1e6))throw std::runtime_error("GLB rotation");x/=n;y/=n;z/=n;w/=n;
        m={(1-2*y*y-2*z*z)*s[0],(2*x*y+2*w*z)*s[0],(2*x*z-2*w*y)*s[0],0,
           (2*x*y-2*w*z)*s[1],(1-2*x*x-2*z*z)*s[1],(2*y*z+2*w*x)*s[1],0,
           (2*x*z+2*w*y)*s[2],(2*y*z-2*w*x)*s[2],(1-2*x*x-2*y*y)*s[2],0,t[0],t[1],t[2],1};
    }
    if(std::abs(m[3])+std::abs(m[7])+std::abs(m[11])+std::abs(m[15]-1)>1e-8)throw std::runtime_error("GLB non-affine");
    return m;
}
struct Range {const uint8_t *data;size_t bytes,stride,count,component;};
struct Binary {
    const Json &root;const uint8_t *data;size_t bytes;
    Range view(size_t i) const {
        const auto &v=root.get("bufferViews").at(i);
        auto off=v.index("byteOffset"),len=v.get("byteLength").index();
        if(v.index("buffer")!=0||off>bytes||len>bytes-off)throw std::runtime_error("GLB buffer view");
        return {data+off,len,v.index("byteStride"),0,0};
    }
    Range accessor(size_t i,const std::string &type) const {
        const auto &a=root.get("accessors").at(i);
        if(a.get("type").str!=type||a.has("sparse"))throw std::runtime_error("GLB accessor type/sparse");
        auto v=view(a.get("bufferView").index());auto offset=a.index("byteOffset");
        v.component=a.get("componentType").index();v.count=a.get("count").index();
        const size_t size=v.component==5121?1:v.component==5123?2:(v.component==5125||v.component==5126)?4:0;
        const size_t elem=size*(type=="VEC3"?3:type=="VEC2"?2:1);
        if(!v.stride)v.stride=elem;
        if(!elem||!v.count||v.count>120000||v.stride<elem||v.stride>252||offset>v.bytes||elem>v.bytes-offset||(v.count-1)>(v.bytes-offset-elem)/v.stride)throw std::runtime_error("GLB accessor bounds");
        v.data+=offset;v.bytes-=offset;return v;
    }
};
} // namespace glb

// PNG decoder supplies a bounded 128x128 RGB image; no external URI resolution.
using GlbDecodePng=std::function<bool(const uint8_t *,size_t,std::vector<uint8_t>&)>;
inline bool ParseGlbModel(const std::vector<uint8_t> &data,const TownVolumePalette &palette,
    const GlbDecodePng &decode,ArchitectureModel &out,std::string &error)
{
    using namespace glb;
    try {
        if(data.size()<20||data.size()>GlbMaxBytes||U32(data.data())!=0x46546c67||U32(data.data()+4)!=2||U32(data.data()+8)!=data.size())throw std::runtime_error("Not GLB 2.0");
        size_t pos=12;const uint8_t *bin=nullptr;size_t binSize=0;std::string json;
        while(pos<data.size()){
            if(data.size()-pos<8)throw std::runtime_error("GLB chunk header");
            const auto len=U32(data.data()+pos),kind=U32(data.data()+pos+4);pos+=8;
            if(len>data.size()-pos||len%4)throw std::runtime_error("GLB chunk bounds");
            if(kind==0x4e4f534a&&json.empty()&&!bin&&len<=2U*1024U*1024U)json.assign(reinterpret_cast<const char*>(data.data()+pos),len);
            else if(kind==0x004e4942&&!bin&&!json.empty()){bin=data.data()+pos;binSize=len;}
            else throw std::runtime_error("Unsupported GLB chunk");
            pos+=len;
        }
        JsonReader reader{json};auto doc=reader.value();reader.ws();
        if(reader.p!=json.size()||doc.type!=Json::Object||doc.get("asset").get("version").str!="2.0"||!bin||doc.get("buffers").arr.size()!=1)throw std::runtime_error("GLB document");
        const auto &buffer=doc.get("buffers").at(0);
        const auto declared=buffer.get("byteLength").index();
        if(buffer.has("uri")||declared>binSize||binSize-declared>3||!doc.get("extensionsRequired").arr.empty()||!doc.get("skins").arr.empty()||!doc.get("animations").arr.empty())throw std::runtime_error("External/animated/extended GLB unsupported");
        Binary binary{doc,bin,declared};
        ArchitectureModel model{ArchitectureKind::Prop,0,0,0,{},{}};
        model.custom=true;auto materials=std::make_shared<ArchitectureMaterials>();std::map<size_t,uint8_t> mapping;
        auto material=[&](size_t id)->uint8_t {
            auto it=mapping.find(id);if(it!=mapping.end())return it->second;
            if(mapping.size()>=materials->size())throw std::runtime_error("Max five materials");
            uint8_t slot=uint8_t(mapping.size());mapping[id]=slot;
            std::vector<double> rgb{1,1,1,1};std::vector<uint8_t> image;
            if(id!=size_t(-1)){
                const auto &mat=doc.get("materials").at(id);const auto &pbr=mat.get("pbrMetallicRoughness");
                if(mat.has("alphaMode")&&mat.get("alphaMode").str!="OPAQUE")throw std::runtime_error("Opaque materials only");
                if(pbr.has("baseColorFactor"))rgb=Array(pbr.get("baseColorFactor"),4);
                for(auto n:rgb)if(n<0||n>1)throw std::runtime_error("GLB color factor");
                if(pbr.has("baseColorTexture")){
                    const auto &texInfo=pbr.get("baseColorTexture");
                    if(texInfo.index("texCoord")||texInfo.has("extensions"))throw std::runtime_error("Use UV0 without transform");
                    const auto &tex=doc.get("textures").at(texInfo.get("index").index());
                    const auto &img=doc.get("images").at(tex.get("source").index());
                    if(img.has("uri")||img.get("mimeType").str!="image/png")throw std::runtime_error("Embed PNG textures");
                    auto v=binary.view(img.get("bufferView").index());
                    if(!decode||!decode(v.data,v.bytes,image)||image.size()!=128*128*3)throw std::runtime_error("Invalid/big embedded PNG");
                }
            }
            auto &pixels=(*materials)[slot];
            if(image.empty())pixels.fill(ModelPaletteColor(palette,int(255*std::pow(rgb[0],1/2.2)),int(255*std::pow(rgb[1],1/2.2)),int(255*std::pow(rgb[2],1/2.2))));
            else for(size_t i=0;i<pixels.size();++i)pixels[i]=ModelPaletteColor(palette,int(image[i*3]*std::pow(rgb[0],1/2.2)),int(image[i*3+1]*std::pow(rgb[1],1/2.2)),int(image[i*3+2]*std::pow(rgb[2],1/2.2)));
            return slot;
        };
        auto mesh=[&](size_t id,Matrix m) {
            for(const auto &prim:doc.get("meshes").at(id).get("primitives").arr){
                if(prim.index("mode",4)!=4||prim.has("targets")||prim.has("extensions"))throw std::runtime_error("Only plain triangle meshes");
                const auto &attrs=prim.get("attributes");
                auto v=binary.accessor(attrs.get("POSITION").index(),"VEC3");if(v.component!=5126||v.count>65535-model.vertices.size())throw std::runtime_error("Vertex limit/format");
                Range uv{};if(attrs.has("TEXCOORD_0")){uv=binary.accessor(attrs.get("TEXCOORD_0").index(),"VEC2");if(uv.count!=v.count||uv.component!=5126)throw std::runtime_error("Use float UV0");}
                size_t base=model.vertices.size();
                for(size_t i=0;i<v.count;++i){
                    const auto *p=v.data+i*v.stride;const auto x=Float(p),y=Float(p+4),z=Float(p+8);
                    const double a=m[0]*x+m[4]*y+m[8]*z+m[12],b=m[1]*x+m[5]*y+m[9]*z+m[13],c=m[2]*x+m[6]*y+m[10]*z+m[14];
                    if(!std::isfinite(a)||!std::isfinite(b)||!std::isfinite(c)||std::max({std::abs(a),std::abs(b),std::abs(c)})>10000)throw std::runtime_error("GLB vertex bounds");
                    model.vertices.push_back({a,-c,b});
                    const Vec2 tex=uv.data?Vec2{Float(uv.data+i*uv.stride),Float(uv.data+i*uv.stride+4)}:Vec2{0,0};
                    if(std::abs(tex.x)>1024||std::abs(tex.y)>1024)throw std::runtime_error("GLB UV bounds");
                    model.uv.push_back(tex);
                }
                Range indices{};size_t count=v.count;
                if(prim.has("indices")){indices=binary.accessor(prim.get("indices").index(),"SCALAR");if(indices.component!=5121&&indices.component!=5123&&indices.component!=5125)throw std::runtime_error("GLB index format");count=indices.count;}
                if(count%3||count/3>20000-model.faces.size())throw std::runtime_error("Max 20000 triangles");
                const auto materialId=prim.index("material",size_t(-1));
                if(materialId!=size_t(-1)&&doc.get("materials").at(materialId).get("pbrMetallicRoughness").has("baseColorTexture")&&!uv.data)
                    throw std::runtime_error("Textured mesh needs UV0");
                const auto shade=material(materialId);
                auto index=[&](size_t i){if(!indices.data)return i;const auto *p=indices.data+i*indices.stride;return size_t(indices.component==5121?p[0]:indices.component==5123?(uint32_t(p[0])|uint32_t(p[1])<<8):U32(p));};
                for(size_t k=0;k<count;k+=3){auto a=index(k),b=index(k+1),c=index(k+2);if(a>=v.count||b>=v.count||c>=v.count)throw std::runtime_error("GLB index outside vertices");
                    const auto n=VolumeCross(model.vertices[base+b]-model.vertices[base+a],model.vertices[base+c]-model.vertices[base+a]);
                    if(VolumeDot(n,n)<1e-16)continue;
                    model.faces.push_back({{uint16_t(base+a),uint16_t(base+b),uint16_t(base+c)},shade});}
            }
        };
        const auto &nodes=doc.get("nodes");std::vector<bool> active(nodes.arr.size());size_t visits=0;
        std::function<void(size_t,Matrix,unsigned)> visit=[&](size_t i,Matrix parent,unsigned depth){
            if(i>=active.size()||active[i]||depth>32||++visits>512)throw std::runtime_error("GLB node hierarchy");
            active[i]=true;const auto &node=nodes.at(i);if(node.has("skin")||node.has("weights")||node.has("extensions"))throw std::runtime_error("Unsupported node feature");
            auto m=Multiply(parent,Local(node));if(node.has("mesh"))mesh(node.get("mesh").index(),m);
            for(const auto &child:node.get("children").arr)visit(child.index(),m,depth+1);
            active[i]=false;
        };
        const auto &scene=doc.get("scenes").at(doc.index("scene"));
        for(const auto &n:scene.get("nodes").arr)visit(n.index(),Identity(),0);
        if(model.vertices.empty()||model.faces.empty())throw std::runtime_error("No triangles");
        TownVolumePoint lo=model.vertices[0],hi=lo;
        for(auto p:model.vertices){lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
        model.width=std::max(.001,hi.x-lo.x);model.depth=std::max(.001,hi.y-lo.y);model.height=std::max(.001,hi.z-lo.z);
        if(model.width>32||model.depth>32||model.height>26)throw std::runtime_error("Scale model below 32x32x26 tiles");
        for(auto &p:model.vertices)p=p-TownVolumePoint{(lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z};
        model.customMaterials=std::move(materials);out=std::move(model);error.clear();return true;
    } catch(const std::exception &e){error=e.what();return false;}
}
} // namespace devilution::first_person
