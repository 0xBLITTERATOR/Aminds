# R0577 Gate 2 response: the closed world of S (SPEC DS-3.9) on the revision-2 scratch CMakeLists, in check_cores_default.sh CD7's form - scratch only
import re, sys
txt = open(sys.argv[1], encoding="utf-8").read()
m = re.search(r'^set\(_aminds_usb_default OFF\)\nif\((.*?)\)\n', txt, re.S | re.M)
terms = set(re.findall(r"AMINDS_[A-Z0-9_]+", m.group(1)))
inputs = set(re.findall(r"^\s*option\((AMINDS_[A-Z0-9_]+)\b", txt, re.M))
inputs |= set(re.findall(r"^\s*set\((AMINDS_[A-Z0-9_]+)\s[^\n]*?\bCACHE\b", txt, re.M))
inputs |= set(re.findall(r"if\(NOT (AMINDS_[A-Z0-9_]+)\)\s*\n\s*set\(\1\s", txt))
EXEMPT = {"AMINDS_USB_HOST", "AMINDS_USB_KBD", "AMINDS_USB_PTR", "AMINDS_USB_PAD", "AMINDS_SMP", "AMINDS_SMP_CORES", "AMINDS_DISK_MENU", "AMINDS_EXT_DRIVES",
          "AMINDS_CORES_K_ALLP", "AMINDS_CORES_K_PROBE", "AMINDS_IMAGE_NAME", "AMINDS_DISK_IMAGE", "AMINDS_VSYNC_LEAD_US", "AMINDS_SUBSTRATE_PROBE_SKIP"}
print("inputs %d, terms %d, exempt %d" % (len(inputs), len(terms), len(EXEMPT)))
print("unclassified:", sorted(inputs - terms - EXEMPT)); print("stale exemptions:", sorted(EXEMPT - inputs)); print("terms not inputs:", sorted(terms - inputs)); print("terms:", sorted(terms))
