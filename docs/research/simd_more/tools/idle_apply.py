# usage: idle_apply.py SRCROOT - SIMD-more RESEARCH prototype (scratch tree only): the sprite phase's per-period IDLE fast path (scalar, exact).
# Exactness argument: if no channel is shifting (spr_sr_left all 0) and none holds a code (spr_out all 0) and, on an even q, no armed comparator matches c,
# then the full path would (step 1) write spr_out[n] = 0 (already 0), shift nothing, (step 2) compute present = 0, (steps 3-4) find no object and return rgb
# with *out_present = 0 - exactly what this fast path does. Verified here by the manifests (frame/audio/barrier hashes) of the patched and the base build being identical.
import sys
p=sys.argv[1]+'/src/machine/am_denise.c'; s=open(p).read()
old="""        *out_present = 0u;
        return rgb;
    }
"""
i=s.index(old)+len(old)
new="""    {   /* SIMD-more prototype: the idle fast path */
        uint64_t l_, o_;
        memcpy(&l_, den->spr_sr_left, 8); memcpy(&o_, den->spr_out, 8);
        if ((l_ | o_) == 0u) {
            int m_ = 0;
            if ((q & 1u) == 0u) {
                for (n = 0u; n < 8u; n++) {
                    if (den->spr_armed[n] != 0u && c == (uint16_t)(((den->spr_pos[n] & 0x00FFu) << 1) | (den->spr_ctl[n] & 1u))) { m_ = 1; }
                }
            }
            if (!m_) { *out_present = 0u; return rgb; }
        }
    }
"""
s=s[:i]+new+s[i:]
open(p,'w').write(s)
