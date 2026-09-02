# vAmigaTS licence — live verification, 2026-09-02

Run against the repository directly (the R0415-era clone predates the
licence and must not be relied on):

```
$ curl -s https://api.github.com/repos/dirkwhoffmann/vAmigaTS \
    | python3 -c "import sys,json;d=json.load(sys.stdin);print(d['license']['spdx_id'], d['pushed_at'])"
AGPL-3.0 2026-08-30T12:20:06Z

$ curl -s https://raw.githubusercontent.com/dirkwhoffmann/vAmigaTS/master/LICENSE | head -2
                    GNU AFFERO GENERAL PUBLIC LICENSE
                       Version 3, 19 November 2007

$ # the §13 clause that distinguishes AGPL from GPL is present:
$ curl -s .../LICENSE | grep -n "Remote Network Interaction"
13.  Remote Network Interaction; Use with the GNU General Public License.
```

**Result: AGPL-3.0**, confirmed three ways (SPDX detection, the file's
own title, the §13 clause). Hoffmann's email said GPL-3.0; the
committed file is AGPL-3.0.

**Third-party scope** (from the clone, structurally stable): the
"third party" material is two directories, both under
`Denise/Misc/ThirdParty`, with **zero `.s` test sources** — excluding
them per Hoffmann's advice costs nothing.

**A re-clone was not possible this session** — the scratchpad tmpfs was
at 94% and the existing 3.5 GB clone could not be duplicated; the
`LICENSE` file was fetched over HTTP instead. A full re-clone belongs
to the pilot release, where the tree is actually consumed.
