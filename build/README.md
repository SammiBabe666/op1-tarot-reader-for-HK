# Builds

| File | What | Status |
|---|---|---|
| `tarot.knl` | Functional test build: the complete plugin as a Help view (`view:tarot`), compiled for the OP-1 (bfin-elf GCC 13.3.0, Hundekraft 3.4 packer). Needs Hundekraft 3.4 | Built and checked with Hundekraft's reference loader (claims `view:tarot`, cold tier OK). **Not yet tested on hardware.** |

SHA-256 `5e68a4d8a09524afaa4420b032651796e38611d8d6a11207e085920dd391304d` (335,112 bytes).

A final distributable `.knl` will be added here once the test build has passed the hardware checks in
[docs/TEST_CHECKLIST.md](../docs/TEST_CHECKLIST.md).
