# Intuition keyboard control of the mouse pointer (R0564 Gate 0 source record)

Question: which keys move Intuition's pointer and press the mouse buttons from
the keyboard alone, and does this apply to Kickstart/Workbench 1.3 (V34)?

Base URL: http://amigadev.elowar.com/read/ADCD_2.1/
All quotations are verbatim from the fetched node text (HTML tags stripped).
Source: Amiga ROM Kernel Reference Manual: Libraries, 3rd edition (ADCD 2.1),
Libraries_Manual_guide, chapter 10 "Intuition Mouse and Keyboard".

## 1. The primary passage

URL: http://amigadev.elowar.com/read/ADCD_2.1/Libraries_Manual_guide/node01F0.html
Node: "10 / The Keyboard / Keyboard Control of the Pointer"
(chapter entry: .../Libraries_Manual_guide/node01E4.html, "10 Intuition Mouse and Keyboard")

Full text of the node:

> All Intuition mouse activities can be emulated using the keyboard, by
> combining the Amiga command keys with other keystrokes.
>
> The pointer can be moved by holding down either Amiga key along with one
> of the four cursor keys. The mouse pointer accelerates the longer these
> keys are held down. Additionally, holding down either Shift key will make
> the pointer jump in larger increments. The pointer position may also be
> adjusted in very fine increments through this technique. By holding down
> either Amiga key and briefly pressing one of the cursor keys, the pointer
> may be moved one pixel in any direction.
>
> Press the left Alt key and either one of the Amiga keys simultaneously
> emulates the left button of the mouse.  Similarly, pressing the right Alt
> key and either one of the Amiga keys simultaneously emulates the right
> button of the mouse.  These key combinations permit users to make gadget
> selections and perform menu operations using the keyboard alone.

## 2. Verdict on each part of the recollection

| Part of the recollection | Verdict | Carrying sentence |
|---|---|---|
| Hold a left OR right Amiga key + cursor keys moves the pointer | CONFIRMED | "The pointer can be moved by holding down either Amiga key along with one of the four cursor keys." |
| Pointer accelerates while held | CONFIRMED (extra) | "The mouse pointer accelerates the longer these keys are held down." |
| Shift gives larger steps | CONFIRMED | "holding down either Shift key will make the pointer jump in larger increments." |
| Fine (1 pixel) steps | CONFIRMED (extra) | "By holding down either Amiga key and briefly pressing one of the cursor keys, the pointer may be moved one pixel in any direction." |
| Left Alt + Amiga = left mouse button | CONFIRMED, with refinement: EITHER Amiga key | "Press the left Alt key and either one of the Amiga keys simultaneously emulates the left button of the mouse." |
| Right Alt + Amiga = right mouse button | CONFIRMED, with refinement: EITHER Amiga key | "Similarly, pressing the right Alt key and either one of the Amiga keys simultaneously emulates the right button of the mouse." |

So the pairing is Left Alt = left button, Right Alt = right button, each with
either Amiga key (left or right). The text does not say that the left Alt must
pair with the left Amiga key; it says "either one of the Amiga keys".

## 3. Corroboration (the printed book's index; same edition)

URL: http://amigadev.elowar.com/read/ADCD_2.1/Libraries_Manual_guide/node009D.html
(index entry): "Right Amiga Key, 184 - with Alt key, 176"
URL: http://amigadev.elowar.com/read/ADCD_2.1/Libraries_Manual_guide/node002F.html
(index entry): "Alt Key, 282 - with right Amiga key, 176"
These point to the same printed-book page (176), i.e. the keyboard-pointer
passage; they add nothing to the content, only confirm the passage's location
in the book.

Chapter 10 introduction (node01E4.html): "It also describes the use of the
keyboard, both as a character input device and as an alternate method of
controlling the mouse pointer."

## 4. Related but DIFFERENT facts (do not conflate)

(a) Intuition's left-Amiga shortcuts.
URL: http://amigadev.elowar.com/read/ADCD_2.1/Libraries_Manual_guide/node01F1.html
Node: "10 / The Keyboard / Intuition Keyboard Shortcuts"
> "left Amiga + mouse select button   Screen drag from any point."
> "Many of these keyboard commands may be remapped through the IControl Preferences editor.  Do not rely on the values reported here."
Note: the IControl remark concerns the shortcut table (Table 10-2); the node
for pointer control (node01F0) carries no such remark and no version remark.

(b) Amiga qualifier bits.
URL: http://amigadev.elowar.com/read/ADCD_2.1/Libraries_Manual_guide/node01F3.html
> "The left Alt key sets the IEQUALIFIER_LALT bit and the right Alt key sets the IEQUALIFIER_RALT bit."
> "The left Amiga key is recognized by the Qualifier bit IEQUALIFIER_LCOMMAND, and the right Amiga key by IEQUALIFIER_RCOMMAND."

(c) The same chord is independently used for the CDTV/A570 remote-controller
emulation (a different mechanism: an application convention, not Intuition's
pointer driver). Amiga Mail Vol. 2, node0148 "Emulating the Remote Controller":
http://amigadev.elowar.com/read/ADCD_2.1/AmigaMail_Vol2_guide/node0148.html
> "'A' button       Left Alt + Left Amiga," ... "Left button"
> "'B' button       Right Alt + Right Amiga" ... "Right button"
Context: A570 text (node0145 "Kickstart 1.3 vs. 2.04") says the A570 connects
"to either an A500 running Kickstart 1.3 or 2.04"; this is about CDTV
software, NOT a statement that Intuition's pointer keys exist in 1.3. Cited
only so it is not mistaken for version evidence.

## 5. Version finding (1.3 vs 2.0)

The ADCD 2.1 text (node01F0) states that the feature exists. It contains NO
version qualifier: no "V34", "V36", "1.3", "2.0", "new in", or "since". I
searched the full text of all Libraries_Manual_guide (1559 nodes),
AmigaMail_Vol2_guide (538), Hardware_Manual_guide (745) and Devices_Manual_guide
(776) nodes for Alt/Amiga/emulate/keyboard-mouse phrasing; no node dates the
feature. The Libraries manual is the 3rd edition (2.0/V36). Hence from
primary text in hand: the feature exists in 2.0-era Intuition; whether
V34 (1.3) has it is NOT settled by these sources.

The Libraries manual's own list of 1.3-compat topics (nodes 001E "1.3
Compatibility Issues", 0222-0226 "Preferences in 1.3 and Older Versions")
does not mention keyboard pointer control.

## 6. Not established

- That Kickstart/Workbench 1.3 (V34) Intuition implements keyboard pointer
  control. No Commodore 1.3-era document (A500 user manual, "Introduction to
  the Commodore Amiga 500", Workbench 1.3 manual, 1.2/1.3 ROM Kernel
  Reference Manual: Libraries & Devices 1st/2nd edition) was available in the
  authorized online set; ADCD 2.1 does not include them.
- Whether the "accelerates" behaviour, the Shift "larger increments", and the
  one-pixel fine step exist in V34, or were added in V36. Not sourced.
- The actual step sizes (pixels per event), acceleration curve and key-repeat
  interplay: the text gives none. For the emulator these would have to come
  from the Intuition implementation (not an authorized source here) or be
  chosen as an explicitly recorded approximation.
- Whether the Amiga-key part of the chord is passed on to the application
  or consumed by Intuition: node01F1 says Intuition removes its own shortcut
  sequences from the input stream; the pointer-emulation node does not say.
- Whether Alt+Amiga is also affected by the IControl Preferences remap
  mentioned in node01F1 (it states this only for the Table 10-2 shortcuts).
- Not checked: Includes_and_Autodocs_2._guide / _3._guide (intuition.library
  autodocs, devices/inputevent.h). Suggested follow-up if a version statement
  is wanted: the Intuition autodocs for the pointer-emulation text, and a
  1.3-era Commodore manual to settle V34.
