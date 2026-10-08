# Isolated native Hypershot child resource candidate

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Prepared offline only; not installed or runtime-accepted by this agent.

`rc3-with-native-hypershot-d1.psarc` SHA256:
`3EC64F15BD1E93D88F8686163E943E35E9DCAD1DAA9DCE89C5A99F5154EC31C1`.

Baseline is the existing traversal archive `../traversal-assets/rc3-with-native-traversal.psarc`, SHA256 `232D55F02A60148AE7B55618FAE9D78B873B94FCE848E824601CDF0A3C2BDAFD`. Packaging uses `tools/psarc_replace_grow.py`. `archive-manifest.json` proves exactly three replacements, unchanged manifest, and all 8,090 other compressed entry payloads byte-identical.

The added class is native **00D1**, not a substitute model. Native D0 callback812628E8 reads child pvar14 and creates it through81267354 at81262942. Factory allocates D1 with pvar80; its callback is81267416. D0 maintains child position/basis from its original bone0. Therefore the prior D0/AD-only graft lacked a real controller dependency.

`graft_d1.py` uses the established native traversal graft workflow. Source is stock Vita level1: model bytes776440..776F20 (2,784 bytes), primary mesh90, no secondary mesh. It appends vertex span source3040128/length12832, index span3052960/length2820, and source texture725 (43,712 pixel bytes) as new texture1014. Self-relative model pointers stay intact; GPU stream offsets and material texture IDs are rebased. The relocated model table preserves every prior row; the texture table retains 64 spare runtime records.

Validation passes with 166 model rows, zero errors and zero warnings. Every prior engine byte is identical except the three necessary header fields at00,54,58; prior vertex and VRAM payloads are exact prefixes. No gameplay, sound, animation bank, callback or executable payload is replaced.

| Replaced entry under rc3/psp2data/level44 | Bytes | SHA256 |
|---|---:|---|
| engine.ps3 | 8186604 | 0327CC1A4A841F1C8FBEB6842CE76EFA7223751E944A68F61B0320F53442E7B6 |
| engine_vert.ps3 | 6691076 | D818D951F07EDB7EF019B70DA71A61C7C38134168DEB17100F44064748324D13 |
| vram.ps3 | 34128096 | 33DF532615EECC88B2215EC83E4102BFF24EB1E4D848F689B9F2B86A3344097B |

This closes the proven lazy child-model dependency, not the entire traversal feature. Native selection, D0/D1 construction and updates, Circle attachment, rope rendering, states43/44, release, chaining, firearm restoration, death and Quit/reentry still require runtime acceptance. Code admission checks both resource mappings and exact callbacks before allowing the automatic handoff.
