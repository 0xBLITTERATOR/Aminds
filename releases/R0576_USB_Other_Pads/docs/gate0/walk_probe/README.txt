R0576 Gate 0 probe (host only, nothing on the board). Builds and runs the SHIPPED, unmodified src/hal/usbhid/am_hid_descriptor.c
on three hand-written descriptors:
  nice -n 19 gcc -I src/hal/usbhid walk_probe.c src/hal/usbhid/am_hid_descriptor.c -o walk_probe && ./walk_probe
Sources of the bytes: the boot mouse is HID 1.11 Appendix B.2 (the report-protocol form of a mouse); the joystick is HID 1.11 Appendix D.1
(text layer ref-notes-usb/spectxt/hid1_11.pdf.txt lines 3195-3240); the third is written for this probe (two Report IDs).
Output at main 7b1616e4: walk_probe_output.txt.
