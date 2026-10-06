def edit(p, pairs):
    s=open(p).read()
    for a,b in pairs:
        assert a in s, (p,a[:70]); s=s.replace(a,b,1)
    open(p,'w').write(s)
edit('include/aminds/am_machine.h',[
 ('#include "aminds/am_paula.h"','#include "aminds/am_present.h"        /* R0528 PROTOTYPE 2: the presentation hand-off, a member */\n#include "aminds/am_paula.h"'),
 ('    uint8_t line_attached;\n    const am_machine_profile_t *profile;','    uint8_t line_attached;\n    am_present_log_t pres_log;   /* R0528 PROTOTYPE 2 */\n    const am_machine_profile_t *profile;'),
])
edit('src/machine/am_machine.c',[
 ('    machine->profile = profile;\n','    machine->profile = profile;\n    memset(&machine->pres_log, 0, sizeof machine->pres_log);\n    am_bus_present_start(&machine->bus, &machine->pres_log);\n'),
 ('#ifdef AM_PRES_STEP\n    am_bus_present(&machine->bus);   /* R0528 PROTOTYPE V2: the boundary is every step end */\n#endif\n    return AM_OK;','    am_bus_present(&machine->bus);   /* R0528 PROTOTYPE 2: the boundary is every step end */\n    return AM_OK;'),
 ('    am_bus_paula_sync(&machine->bus);\n    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {\n        return AM_ERROR_CAPACITY;\n    }\n    return AM_OK;\n}\n\nstatic am_status_t machine_step','    am_bus_paula_sync(&machine->bus);\n    am_bus_present(&machine->bus);\n    if (machine->paula.ring_overflow || machine->chipset.den_record_overflow) {\n        return AM_ERROR_CAPACITY;\n    }\n    return AM_OK;\n}\n\nstatic am_status_t machine_step'),
 ('    return am_bus_display_attach(&machine->bus, sink);','    am_bus_present(&machine->bus);\n    return am_bus_display_attach(&machine->bus, sink);'),
 ('    return am_bus_display_detach(&machine->bus);','    am_bus_present(&machine->bus);\n    return am_bus_display_detach(&machine->bus);'),
])
edit('tools/refexport/refexport.c',[('    (void)am_machine_present_start(&s->m, &g_plog);','    (void)g_plog;')])
print("patched")
