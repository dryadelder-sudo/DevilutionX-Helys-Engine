#version 450
layout(location=0) in vec4 clipPosition;
layout(location=1) in vec2 texCoord;
layout(location=2) in uvec4 surface;
layout(location=3) in int nativeLight;
layout(location=4) in vec3 sourcePosition;
layout(location=0) out vec2 uv;
layout(location=1) flat out uvec4 meta;
layout(location=2) flat out int light;
layout(location=3) out vec3 worldPosition;
layout(set=0, binding=0, std430) readonly buffer VertexScene { uint words[]; } sceneData;
layout(push_constant) uniform WorldCamera {
    vec4 axis;
    vec4 lens;
    vec4 depth;
    uint billboardOrder;
    uint geometryMode;
    uint geometryColor;
    uint projectionMode;
    float originX;
    float isoDepthScale;
    float pitchCos;
    float pitchSin;
} camera;
void main() {
    vec4 position = clipPosition;
    uv=texCoord;meta=surface;light=nativeLight;
    worldPosition=(surface.w&2048u)!=0u?position.xyz:sourcePosition;
    if (camera.geometryMode != 0u) {
        uv = vec2(0.0);
        light = 0;
        meta = uvec4(camera.geometryColor, 0u, 5u, 8u);
        if (camera.geometryMode == 2u) {
            uint instance = uint(gl_InstanceIndex);
            vec2 shift = vec2(float(instance % 13u), float((instance / 13u) % 17u)) * 0.0007;
            gl_Position = vec4(position.xy + shift, position.z + float(instance) * 0.00019, 1.0);
            return;
        }
        // The native walkable floor has priority at coincident surfaces.
        if (camera.geometryMode == 3u) position.z -= 0.015;
        vec2 oct = unpackSnorm2x16(uint(nativeLight));
        vec3 normal = vec3(oct, 1.0 - abs(oct.x) - abs(oct.y));
        if (normal.z < 0.0) {
            vec2 signs = mix(vec2(-1.0), vec2(1.0), greaterThanEqual(normal.xy, vec2(0.0)));
            normal.xy = (1.0 - abs(normal.yx)) * signs;
        }
        uv.x = .30 + .70 * max(0.0, dot(normalize(normal), normalize(vec3(-.48,.35,.80))));
        meta.w = 2048u | 8192u;
    } else if (gl_InstanceIndex != 0) {
        const uint corners[6] = uint[6](0u, 1u, 2u, 0u, 2u, 3u);
        uint corner = corners[gl_VertexIndex];
        uint address = sceneData.words[camera.billboardOrder + uint(gl_InstanceIndex) - 1u];
        float halfWidth = uintBitsToFloat(sceneData.words[address + 4u]);
        position = vec4(uintBitsToFloat(sceneData.words[address]), uintBitsToFloat(sceneData.words[address + 1u]),
            uintBitsToFloat(sceneData.words[address + (corner < 2u ? 3u : 2u)]),
            corner == 0u || corner == 3u ? -halfWidth : halfWidth);
        uv = vec2(corner == 1u || corner == 2u ? 1.0 : 0.0, corner >= 2u ? 1.0 : 0.0);
        meta = uvec4(sceneData.words[address + 5u], sceneData.words[address + 6u], 7u, 16u | 2048u | 4096u);
        light = int(sceneData.words[address + 7u]);
    }
    gl_Position = position;
    const uint modelSpaceTerrain = 2048u;
    if ((meta.w & modelSpaceTerrain) != 0u) {
        vec2 delta = position.xy - camera.lens.xy;
        float z = dot(delta, camera.axis.xy);
        float side = dot(delta, camera.axis.zw);
        if ((meta.w & 4096u) != 0u) side += position.w;
        if (camera.projectionMode == 1u) {
            float y = camera.depth.y + camera.lens.w * (-z * 0.5 - position.z * 0.8660254038);
            gl_Position = vec4(camera.originX + side * camera.lens.z,
                y * camera.depth.w + camera.depth.w - 1.0,
                0.5 + (z * 0.8660254038 - position.z * 0.5) * camera.isoDepthScale, 1.0);
            meta.w &= ~(modelSpaceTerrain | 4096u);
            return;
        }
        float down = camera.depth.x - position.z;
        float tiltedDepth = camera.pitchCos * z - camera.pitchSin * down;
        float tiltedDown = camera.pitchSin * z + camera.pitchCos * down;
        z = tiltedDepth;
        float y = camera.depth.y * z + camera.lens.w * tiltedDown;
        gl_Position = vec4(side * camera.lens.z,
            y * camera.depth.w + z * (camera.depth.w - 1.0),
            camera.depth.z * (z - 0.04), z);
        meta.w &= ~(modelSpaceTerrain | 4096u);
    }
}
