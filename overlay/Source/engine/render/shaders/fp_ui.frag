#version 450
// The world and foreground are still native palette indices in the first
// subpass. Execute all native UI operations in their original order, then
// resolve RGB exactly once. No host framebuffer or GPU readback.
layout(set=0,binding=0,std430) readonly buffer IndexedData { uint words[]; } data;
layout(set=0,binding=1) uniform sampler2D indexedWorld;
layout(location=0) in vec2 uv;
layout(location=1) flat in uvec4 meta;
layout(location=2) flat in int light;
layout(location=0) out vec4 outputColor;

uint byteAt(uint base,uint i) {
    return (data.words[base+i/4u]>>((i%4u)*8u))&255u;
}
uint word16At(uint base,uint i) {
    return (data.words[base+i/2u]>>((i%2u)*16u))&65535u;
}
uint baseAt(uvec2 p,uint h) {
    uvec2 logical=uvec2(data.words[h],data.words[h+1u]);
    ivec2 extent=textureSize(indexedWorld,0);
    ivec2 samplePos=clamp(ivec2((vec2(p)+0.5)*vec2(extent)/vec2(logical)),ivec2(0),extent-1);
    return uint(round(texelFetch(indexedWorld,samplePos,0).r*255.0));
}
uvec2 binFor(uvec2 p,uint h) {
    uint tile=data.words[h+7u];
    uint i=(p.y/tile)*data.words[h+2u]+p.x/tile;
    uint bin=data.words[h+3u]+i*2u;
    return uvec2(data.words[bin],data.words[bin+1u]);
}
bool hit(uint r,uvec2 p,out uvec2 local) {
    uvec2 origin=uvec2(data.words[r+1u],data.words[r+2u]);
    uvec2 size=uvec2(data.words[r+3u],data.words[r+4u]);
    if(any(lessThan(p,origin)))return false;
    local=p-origin;
    return all(lessThan(local,size));
}
uint applyNative(uint r,uvec2 local,uint c,uint h) {
    uint op=data.words[r],arg=data.words[r+5u];
    if(op==0u)return arg;
    if(op==4u)return byteAt(arg,c);
    uint src=arg;
    if(op==1u||op==3u) {
        uint i=local.y*data.words[r+3u]+local.x;
        uint covered=word16At(arg,i);
        if(covered==0u)return c;
        src=covered&255u;
    }
    if(op==2u||op==3u)return byteAt(data.words[h+5u],src*256u+c);
    if(op==1u)return src;
    return c;
}
// Copy and zoom sample the target before their own command. Commands always
// point backwards; nested reads use an explicit, host-validated stack.
uvec2 readPosition(uint r,uvec2 local) {
    if(data.words[r]==6u) {
        uint flags=data.words[r+7u];
        local=(local+uvec2(flags&1u,(flags>>1u)&1u))/2u;
    }
    return uvec2(data.words[r+5u],data.words[r+6u])+local;
}
uint replayPlain(uvec2 p,uint limit,uint h) {
    uint c=baseAt(p,h);
    uvec2 bin=binFor(p,h);
    for(uint j=0u;j<bin.y;++j) {
        uint id=data.words[bin.x+j];
        if(id>=limit)break;
        uint r=data.words[h+4u]+id*8u;
        uvec2 local;
        if(hit(r,p,local))c=applyNative(r,local,c,h);
    }
    return c;
}
const int TargetReadLimit=8;
struct TargetRead {
    uvec2 position;
    uvec2 bin;
    uint next;
    uint limit;
    uint color;
    bool keepZero;
};
TargetRead beginRead(uvec2 p,uint limit,uint h,bool keepZero) {
    return TargetRead(p,binFor(p,h),0u,limit,baseAt(p,h),keepZero);
}
uint replaySource(uvec2 p,uint limit,uint h) {
    TargetRead stack[TargetReadLimit];
    int level=0;
    stack[0]=beginRead(p,limit,h,false);
    while(level>=0) {
        uint next=stack[level].next;
        uvec2 bin=stack[level].bin;
        uint id=next<bin.y?data.words[bin.x+next]:stack[level].limit;
        if(id>=stack[level].limit) {
            uint color=stack[level].color;
            bool keepZero=stack[level].keepZero;
            if(level==0)return color;
            --level;
            if(!keepZero||color!=0u)stack[level].color=color;
            continue;
        }
        ++stack[level].next;
        uint r=data.words[h+4u]+id*8u;
        uvec2 local;
        if(!hit(r,stack[level].position,local))continue;
        uint op=data.words[r],flags=data.words[r+7u];
        if(op!=5u&&op!=6u) {
            stack[level].color=applyNative(r,local,stack[level].color,h);
            continue;
        }
        uvec2 source=readPosition(r,local);
        bool keepZero=op==5u&&(flags&1u)!=0u;
        if((flags>>8u)<=1u) {
            uint color=replayPlain(source,id,h);
            if(!keepZero||color!=0u)stack[level].color=color;
        } else if(level+1<TargetReadLimit) {
            ++level;
            stack[level]=beginRead(source,id,h,keepZero);
        }
    }
    return 0u;
}
uint replay(uvec2 p,uint c,uint h) {
    uvec2 bin=binFor(p,h);
    for(uint j=0u;j<bin.y;++j) {
        uint id=data.words[bin.x+j],r=data.words[h+4u]+id*8u;
        uvec2 local;
        if(!hit(r,p,local))continue;
        uint op=data.words[r];
        if(op==5u||op==6u) {
            uint flags=data.words[r+7u];
            uvec2 source=readPosition(r,local);
            uint src=(flags>>8u)<=1u?replayPlain(source,id,h):replaySource(source,id,h);
            if(op==6u||(flags&1u)==0u||src!=0u)c=src;
        } else c=applyNative(r,local,c,h);
    }
    return c;
}
void main() {
    // Original virtual-gamepad RGBA assets are composed last, in this same
    // UI subpass, using the existing premultiplied-alpha blend contract.
    if((meta.w&128u)!=0u) {
        if(gl_FragCoord.y>=float(light))discard;
        ivec2 pixel=ivec2(floor(uv));
        int grain=((pixel.x/2)*13+(pixel.y/2)*7)%11;
        uint rgba=data.words[meta.x+(grain==0?2u:grain<4?1u:0u)];
        outputColor=unpackUnorm4x8(rgba);
        return;
    }
    if((meta.w&32u)!=0u) {
        if((meta.w&64u)!=0u&&gl_FragCoord.y>=float(light))discard;
        uvec2 size=uvec2(meta.y,meta.z);
        uvec2 texel=min(uvec2(floor(clamp(uv,vec2(0),vec2(1))*vec2(size))),size-uvec2(1));
        uint rgba=data.words[meta.x+texel.y*size.x+texel.x];
        if((rgba>>24u)==0u)discard;
        outputColor=vec4(float(rgba&255u),float((rgba>>8u)&255u),float((rgba>>16u)&255u),float(rgba>>24u))/255.0;
        return;
    }
    uint h=meta.x;
    uvec2 size=uvec2(data.words[h],data.words[h+1u]);
    uvec2 p=min(uvec2(floor(clamp(uv,vec2(0),vec2(1))*vec2(size))),size-uvec2(1));
    uint index=uint(round(texelFetch(indexedWorld,ivec2(gl_FragCoord.xy),0).r*255.0));
    uint rgb=data.words[4u+replay(p,index,h)];
    outputColor=vec4(float(rgb&255u),float((rgb>>8u)&255u),float((rgb>>16u)&255u),255.0)/255.0;
}
