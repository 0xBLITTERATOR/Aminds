EV_INTEL_XHCI_ADOPTERS - Intel's xHCI adopter terms, read (R0566 Gate 0; N6 a)
==============================================================================

His decision, as received (2026-11-22): N6 "a: tutte raccomandate
(Recommended)", i.e. N6 a: "Le leggo al Gate 0 di P1 e torno da te solo se
vincolano qualcosa." (docs/research/usb_native/roadmap_v2_3_domande.md, N6).

Document: "EXTENSIBLE HOST CONTROLLER INTERFACE (xHCI) SPECIFICATION FOR
UNIVERSAL SERIAL BUS - ADOPTERS AGREEMENT", footer "USB XHCI Adopter Agmt
(12.08.08)", 7 pages, sha256 dcde8199...39ec (sources_r0566.md item 4: where it
was found, why Intel's own link is dead). Read cover to cover. Not legal
advice: the session's reading, recorded so that it can be checked.

What it is (verbatim, with sections):
- Parties: "by and between Intel Corporation ... and the adopting party,
  including its Affiliates, set forth below ('Adopter')"; effective only when
  signed by both (6.1 "This Agreement shall become effective upon the date
  this Agreement is executed by Intel, following execution by Adopter").
- 1.4 "'Adoption Period' means any time prior to the first sale by Adopter ...
  of a product that includes a Compliant Portion."
- 1.6 "'Compliant Portion' means only those specific portions of products
  (hardware, software or combinations thereof) that: (i) implement and are
  compliant with all relevant portions of the Final Specification; and (ii) are
  within the bounds of the Scope."
- 1.10 "Necessary Claims" are patent claims "necessarily infringed by
  implementing those portions of the Final Specification within the bounds of
  the Scope".
- 1.11 "'Scope' means the register interface, data structures, protocols, and
  electrical signaling characteristics solely to the extent disclosed with
  particularity in the Final Specification ...".
- 3.1(a): Intel "agrees to grant to Adopter a non-exclusive, world-wide license
  under Necessary Claims ... to make, have made, use, import, sell, offer to
  sell, and otherwise distribute and dispose of Compliant Portions ... on a
  royalty-free basis ... conditioned upon Adopter's grant of a reciprocal
  license". 3.1(b): the Adopter's reciprocal grant of its own Necessary Claims.
- 3.2: a copyright licence "to reproduce the Final Specification as necessary
  in order to exercise the patent rights granted".
- 4: non-assertion of the names "Extensible USB Host Controller Interface",
  "USB xHCI", "xHCI"; 4.3: if the Trade Names are used, "only ... to label and
  promote products in which all included features and functions reasonably
  capable of being implemented as Compliant Portions have been so implemented".
- 5.1: five years' term; 6.2 "No Other Licenses"; 6.5 New York law.

Reading against Aminds:
R1 It binds only a party that signs it. Nothing in it conditions reading the
   specification, or writing software from it, on signing. Aminds has not
   signed it and is not asked to. => It binds nothing in this milestone. By
   N6 a, it does not go back to him.
R2 The specification's own terms are unchanged by it: "NO LICENSE, EXPRESS OR
   IMPLIED ... TO ANY INTELLECTUAL PROPERTY RIGHTS IS GRANTED BY THIS
   DOCUMENT" and "All rights reserved" (xHCI 1.2c p.2; research E3). The
   project's practice (short attributed extracts, never the document) is the
   one compatible with both; 3.2's reproduction licence is not needed for it.
R3 The one residual, stated so that it is not hidden: a party that does not
   sign receives no licence under the Contributors' Necessary Claims. Whether
   any such patent claim reads on a polled, HID-only xHCI host driver for a
   non-commercial preservation project is not something this session can
   assess. It is the same position as every unsigned implementer of a
   published standard, and the same as USB 2.0's own adopters agreement
   (usb.org package, sources_r0566.md item 1, sections 1.5 and 1.7 of that
   agreement, identically shaped). It creates no obligation and no prohibition,
   so it is recorded here and not put to him as a question. If he ever
   distributes Aminds commercially, or wants the patent licence, signing is
   his decision (the Adoption Period runs until a first sale, 1.4).
R4 Names: the project may call the controller "xHCI" in its code and documents
   as the specification does; 4.3 governs product labelling by adopters only.
R5 The agreement's date (1.1: the specification "considered to have occurred
   on May 21, 2010") is older than revision 1.2c; Intel's page still offers
   this agreement for the current revisions (the link is dead, the document
   is the one Intel's servers carry). No other xHCI adopter text was found.

Outcome for the register: owed item 4 discharged (R-USB-SRC); no row opened.
