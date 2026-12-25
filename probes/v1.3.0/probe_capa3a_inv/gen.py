#!/usr/bin/env python3
import os, subprocess, struct, sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "gen")
os.makedirs(OUT, exist_ok=True)

def compile_spv(name, stage, glsl_src, target="vulkan1.1"):
    src_path = os.path.join(OUT, f"{name}.{stage}")
    spv_path = os.path.join(OUT, f"{name}.{stage}.spv")
    with open(src_path, "w") as f:
        f.write(glsl_src)
    subprocess.check_call(["glslangValidator", "-V", f"--target-env", target, "-o", spv_path, src_path],
                          stdout=subprocess.DEVNULL)
    subprocess.check_call(["spirv-val", "--target-env", target, spv_path])
    data = open(spv_path, "rb").read()
    words = struct.unpack(f"<{len(data)//4}I", data)
    return words

# 1a. Robust SSBO read/write/atomic + divergent offset + descriptor array + shared memory
ROBUST_READ_COMP = """#version 450
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) readonly buffer InArr { uint data[]; } bufs[4];
layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };
layout(push_constant) uniform PC { uint base_off; uint oob_off; uint buf_idx; uint pad; } pc;
void main() {
    uint gid = gl_GlobalInvocationID.x;
    uint bi = pc.buf_idx;
    // Constant-folded in-bounds 4-word read (indices 4..7)
    uint a0 = bufs[bi].data[(1u + 3u) + 0u];
    uint a1 = bufs[bi].data[(1u + 3u) + 1u];
    uint a2 = bufs[bi].data[(1u + 3u) + 2u];
    uint a3 = bufs[bi].data[(1u + 3u) + 3u];
    // Constant-folded out-of-bounds 4-word read (past 64 words)
    uint o0 = bufs[bi].data[(32u + 32u) + 0u];
    uint o1 = bufs[bi].data[(32u + 32u) + 1u];
    uint o2 = bufs[bi].data[(32u + 32u) + 2u];
    uint o3 = bufs[bi].data[(32u + 32u) + 3u];
    // Divergent offset read (in-bounds for gid < 16, OOB for gid >= 16)
    uint dbase = gid * 4u;
    uint d0 = bufs[bi].data[dbase + 0u];
    uint d1 = bufs[bi].data[dbase + 1u];
    uint d2 = bufs[bi].data[dbase + 2u];
    uint d3 = bufs[bi].data[dbase + 3u];
    uint dst = gid * 16u;
    out_data[dst + 0u] = a0; out_data[dst + 1u] = a1; out_data[dst + 2u] = a2; out_data[dst + 3u] = a3;
    out_data[dst + 4u] = o0; out_data[dst + 5u] = o1; out_data[dst + 6u] = o2; out_data[dst + 7u] = o3;
    out_data[dst + 8u] = d0; out_data[dst + 9u] = d1; out_data[dst + 10u] = d2; out_data[dst + 11u] = d3;
    // Straddling boundary read (indices 62..65, last 2 are OOB)
    out_data[dst + 12u] = bufs[bi].data[62u];
    out_data[dst + 13u] = bufs[bi].data[63u];
    out_data[dst + 14u] = bufs[bi].data[64u];
    out_data[dst + 15u] = bufs[bi].data[65u];
}
"""

ROBUST_WRITE_ATOMIC_COMP = """#version 450
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) buffer TargetBuf { uint data[]; } target;
layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };
layout(push_constant) uniform PC { uint base_off; uint oob_off; uint buf_idx; uint pad; } pc;
void main() {
    uint gid = gl_GlobalInvocationID.x;
    // Constant-folded OOB writes (past 64 words)
    target.data[(30u + 34u) + 0u] = 0xbad00001u;
    target.data[(30u + 34u) + 1u] = 0xbad00002u;
    target.data[(30u + 34u) + 2u] = 0xbad00003u;
    target.data[(30u + 34u) + 3u] = 0xbad00004u;
    // Divergent writes: gid < 8 writes in-bounds 32..63, gid >= 8 writes OOB 64..159
    uint idx = 32u + gid * 4u;
    target.data[idx + 0u] = 0x11000000u | gid;
    target.data[idx + 1u] = 0x22000000u | gid;
    target.data[idx + 2u] = 0x33000000u | gid;
    target.data[idx + 3u] = 0x44000000u | gid;
    // Constant-folded & divergent OOB atomics
    uint r0 = atomicAdd(target.data[(40u + 24u) + 10u], 1u);
    uint r1 = atomicAdd(target.data[64u + gid], 0x100u);
    out_data[gid * 2u + 0u] = r0;
    out_data[gid * 2u + 1u] = r1;
}
"""

SHARED_FOLD_COMP = """#version 450
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) readonly buffer InBuf { uint data[]; };
layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };
shared uint sh[128];
void main() {
    uint lid = gl_LocalInvocationID.x;
    sh[lid * 4u + 0u] = data[lid * 4u + 0u];
    sh[lid * 4u + 1u] = data[lid * 4u + 1u];
    sh[lid * 4u + 2u] = data[lid * 4u + 2u];
    sh[lid * 4u + 3u] = data[lid * 4u + 3u];
    barrier();
    uint partner = ((lid ^ 1u) * 4u);
    // Neighboring constant-folded shared loads
    uint s0 = sh[partner + (0u + 0u)];
    uint s1 = sh[partner + (0u + 1u)];
    uint s2 = sh[partner + (1u + 1u)];
    uint s3 = sh[partner + (1u + 2u)];
    out_data[lid * 4u + 0u] = s0;
    out_data[lid * 4u + 1u] = s1;
    out_data[lid * 4u + 2u] = s2;
    out_data[lid * 4u + 3u] = s3;
}
"""

# 2. FAU pairing stress: 56 unique non-LUT pairs + standalone + LUT + push const + neg + uint64
fau_pairs_lines = []
pair_consts = []
for i in range(56):
    a = (0x13579bdf + i * 0x01010101) & 0xffffffff
    b = (0x2468ace1 + i * 0x02030507) & 0xffffffff
    pair_consts.append((a, b))
    # Ensure non-LUT floats/ints in same expr
    fau_pairs_lines.append(f"    acc = (acc ^ (x * {a}u + {b}u)) + (x ^ 0x1927bac5u);")

# Mix in LUT + non-LUT + push_constant + negated non-LUT float constants
FAU_PAIR_COMP = """#version 450
#extension GL_ARB_gpu_shader_int64 : enable
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) readonly buffer InBuf { uint data[]; };
layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };
layout(push_constant) uniform PC { uint k0; uint k1; uint k2; uint k3; } pc;
void main() {
    uint gid = gl_GlobalInvocationID.x;
    uint x = data[gid];
    uint acc = x ^ pc.k0;
""" + "\n".join(fau_pairs_lines) + """
    // Standalone frequent constants (used repeatedly)
    acc = (acc + 0x3b9aca07u) ^ (x * 0x5f3759dfu);
    acc = (acc + 0x3b9aca07u) ^ (acc * 0x5f3759dfu);
    acc = (acc + 0x3b9aca07u) ^ (x * 0x5f3759dfu);
    // LUT constant mixed with non-LUT constant & push constant
    acc = acc + (x * 1u + 0x71e3a92du);
    acc = acc + (x * 0x71e3a92du + pc.k1);
    // Negated non-LUT float constants packed as bits
    float fx = float(int(x & 0xffu) - 128) * 0.00390625;
    float fy = fma(fx, -0.3712345, -0.7123456);
    float fz = fma(fy, 1.0, 0.1938475);
    float fw = fma(fz, -0.6180339, 0.2718281);
    out_data[gid * 2u + 0u] = acc;
    out_data[gid * 2u + 1u] = floatBitsToUint(fw);
}
"""

# 2b. 64-bit constant pairing / ALU stress (requires shaderInt64)
FAU_I64_COMP = """#version 450
#extension GL_ARB_gpu_shader_int64 : require
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) readonly buffer InBuf { uint data[]; };
layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };
layout(push_constant) uniform PC { uint k0; uint k1; uint k2; uint k3; } pc;
void main() {
    uint gid = gl_GlobalInvocationID.x;
    uint64_t a = uint64_t(data[gid]) | (uint64_t(data[gid] ^ 0x55aa33ccu) << 32);
    uint64_t b = a * 0x9e3779b97f4a7c15UL + 0xbf58476d1ce4e5b9UL;
    uint64_t c = (b ^ (b >> 30)) * 0x94d049bb133111ebUL;
    uint64_t d = (c ^ (c >> 31)) + (uint64_t(pc.k0) | (uint64_t(pc.k1) << 32));
    uint64_t e = d + 0x123456789abcdef1UL;
    uint64_t f = (e ^ 0xfedcba9876543210UL) + (a << 7);
    out_data[gid * 2u + 0u] = uint(f & 0xffffffffUL);
    out_data[gid * 2u + 1u] = uint(f >> 32);
}
"""

# 3. MSAA 4x gl_SampleID + high register pressure + blend shader (contains_blend = true)
FS_QUAD_VERT = """#version 450
out gl_PerVertex { vec4 gl_Position; };
void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
"""

# Fragment shader that reads gl_SampleID BEFORE a high-pressure loop with copies,
# then uses gl_SampleID AFTER to produce output color, with dual-source or alpha blend.
def make_sample_id_frag(dual_src=False):
    header = "#version 450\n"
    if dual_src:
        header += "layout(location = 0, index = 0) out vec4 outColor;\n"
        header += "layout(location = 0, index = 1) out vec4 outColor1;\n"
    else:
        header += "layout(location = 0) out vec4 outColor;\n"
    body = header + """layout(set = 0, binding = 0) uniform UBO { uvec4 u[64]; };
void main() {
    uint sid = uint(gl_SampleID);
    uint px = uint(gl_FragCoord.x);
    uint py = uint(gl_FragCoord.y);
    uint seed = px * 17u + py * 31u;
    uvec4 v[8];
    for (int i = 0; i < 8; i++) {
        v[i] = u[i] ^ uvec4(seed + uint(i)*13u, seed ^ uint(i)*7u, px + uint(i), py + uint(i));
    }
    uint s = seed ^ 0x1b873593u;
    for (int k = 0; k < 3; k++) {
        uvec4 t[8];
        for (int i = 0; i < 8; i++) {
            uvec4 o = v[i];
            if (((s >> (k + i)) & 1u) != 0u)
                t[i] = ((o.yzwx ^ uvec4(s + uint(i)*101u)) * uvec4(0x16000003u + uint(i)*1781u)) + u[(k*7 + i*3 + 1) & 63];
            else
                t[i] = (o.wxyz + uvec4(s)) ^ u[(k*5 + i*11 + 2) & 63];
        }
        for (int i = 0; i < 8; i++) {
            v[i] = t[i];
            s = (s ^ v[i].x) * 1664525u + 1013904223u;
        }
    }
    uint h = v[0].x ^ v[3].y ^ v[5].z ^ v[7].w ^ s;
    float r = float((h & 15u) * 4u + sid * 48u) / 255.0;
    float g = float(((h >> 4) & 15u) * 4u + (3u - sid) * 48u) / 255.0;
    float b = float(sid * 64u + 16u) / 255.0;
    outColor = vec4(r, g, b, 0.75);
"""
    if dual_src:
        body += "    outColor1 = vec4(0.5, 0.25, float(sid) * 0.25, 0.5);\n"
    body += "}\n"
    return body

MSAA_READBACK_COMP = """#version 450
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform sampler2DMS msTex;
layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };
void main() {
    ivec2 p = ivec2(gl_GlobalInvocationID.xy);
    if (p.x >= 64 || p.y >= 64) return;
    int base = (p.y * 64 + p.x) * 4;
    for (int s = 0; s < 4; s++) {
        vec4 c = texelFetch(msTex, p, s);
        uint r = uint(round(clamp(c.r, 0.0, 1.0) * 255.0));
        uint g = uint(round(clamp(c.g, 0.0, 1.0) * 255.0));
        uint b = uint(round(clamp(c.b, 0.0, 1.0) * 255.0));
        uint a = uint(round(clamp(c.a, 0.0, 1.0) * 255.0));
        out_data[base + s] = r | (g << 8) | (b << 16) | (a << 24);
    }
}
"""

# 4. Giant CFG shaders: med (~36 blocks) & giant (~80 blocks, >2500 instrs)
def make_cfg_shader(n_blocks, n_vars):
    lines = [
        "#version 450",
        "layout(local_size_x = 32) in;",
        "layout(set = 0, binding = 0) readonly buffer InBuf { uint data[]; };",
        "layout(set = 0, binding = 1) buffer OutBuf { uint out_data[]; };",
        "layout(set = 0, binding = 2) uniform UBO { uvec4 u[64]; };",
        "void main() {",
        "    uint gid = gl_GlobalInvocationID.x;",
        "    uint s = data[gid] ^ 0x1b873593u;",
        f"    uvec4 x[{n_vars}];",
    ]
    for i in range(n_vars):
        lines.append(f"    x[{i}] = u[{i}] ^ uvec4(data[gid + {i}u], gid + {i}u, s + {i*7}u, data[gid + {i+16}u]);")
    for k in range(n_blocks):
        lines.append(f"    if (((s >> {k % 29}) & 1u) != 0u) {{")
        for i in range(n_vars):
            j = (i + 1) % n_vars
            u_idx = (k * 5 + i * 3) % 64
            lines.append(f"        x[{i}] = (x[{i}].yzwx ^ x[{j}]) * uvec4({0x16000003 + k*17 + i*131}u) + u[{u_idx}];")
        lines.append(f"        s = (s ^ x[{k % n_vars}].x) * 1664525u + {1013904223 + k*7}u;")
        lines.append("    } else {")
        for i in range(n_vars):
            j = (i + n_vars - 1) % n_vars
            u_idx = (k * 7 + i * 5 + 1) % 64
            lines.append(f"        x[{i}] = (x[{i}].wxyz + x[{j}]) ^ u[{u_idx}];")
        lines.append(f"        s = (s + x[{k % n_vars}].y) ^ {0x9e3779b9 + k*19}u;")
        lines.append("    }")
    lines.append("    uint acc = s;")
    for i in range(n_vars):
        lines.append(f"    acc ^= x[{i}].x ^ x[{i}].y ^ x[{i}].z ^ x[{i}].w;")
    lines.append("    out_data[gid] = acc;")
    lines.append("}")
    return "\n".join(lines) + "\n"

shaders = [
    ("robust_read", "comp", ROBUST_READ_COMP, "vulkan1.1"),
    ("robust_write_atomic", "comp", ROBUST_WRITE_ATOMIC_COMP, "vulkan1.1"),
    ("shared_fold", "comp", SHARED_FOLD_COMP, "vulkan1.1"),
    ("fau_pair", "comp", FAU_PAIR_COMP, "vulkan1.1"),
    ("fau_i64", "comp", FAU_I64_COMP, "vulkan1.1"),
    ("fs_quad", "vert", FS_QUAD_VERT, "vulkan1.1"),
    ("sample_id_blend", "frag", make_sample_id_frag(False), "vulkan1.1"),
    ("sample_id_dualsrc", "frag", make_sample_id_frag(True), "vulkan1.1"),
    ("msaa_readback", "comp", MSAA_READBACK_COMP, "vulkan1.1"),
    ("med_cfg_32b", "comp", make_cfg_shader(24, 6), "vulkan1.1"),
    ("giant_cfg_80b", "comp", make_cfg_shader(68, 8), "vulkan1.1"),
]

hdr = ["/* Auto-generated SPIR-V headers for probe_capa3a_invariants */", "#pragma once", "#include <stdint.h>"]
for name, stage, src, env in shaders:
    words = compile_spv(name, stage, src, env)
    print(f"Compiled {name}.{stage}: {len(words)*4} bytes")
    hdr.append(f"static const uint32_t spv_{name}[] = {{")
    for i in range(0, len(words), 8):
        hdr.append("    " + ", ".join(f"0x{w:08x}u" for w in words[i:i+8]) + ",")
    hdr.append("};")

with open(os.path.join(OUT, "inv_shaders.h"), "w") as f:
    f.write("\n".join(hdr) + "\n")
print("Wrote inv_shaders.h")
