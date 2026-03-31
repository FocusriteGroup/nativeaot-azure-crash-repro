# NativeAOT Shared Library Crash on GitHub Actions Runners

Minimal reproduction for a NativeAOT shared library (`NativeLib=Shared`) crash on GitHub Actions runners (Azure VMs).

## The bug

A NativeAOT-compiled `.so` segfaults/aborts when loaded via `dlopen` and any exported function is called. The crash occurs in the NativeAOT runtime initialization code (`pthread_setspecific` fails), before any user code executes.

**The same binary works on WSL2** with the same Ubuntu version and glibc. The issue is specific to Azure-kernel VMs used by GitHub Actions runners.

## Quick summary

| Environment | Kernel | Result |
|---|---|---|
| GitHub Actions `ubuntu-24.04` | 6.17.0-azure | **CRASH** |
| GitHub Actions `ubuntu-22.04` | 6.8.0-azure | **CRASH** |
| WSL2 Ubuntu 24.04 | 6.6.87-WSL2 | **Pass** |
| Docker container on GH Actions | 6.17.0-azure (host) | **TBD** |

Affects both .NET 9 and .NET 10 NativeAOT, both Debug and Release builds.

## Reproduction

### Build the shared library

```bash
dotnet publish NativeLib/NativeLib.csproj /p:NativeLib=Shared -r linux-x64 -c Release
```

### Test from C

```bash
gcc -o test TestConsumer/test.c -ldl
LD_LIBRARY_PATH=. ./test ./NativeLib.so
```

**Expected:** prints `Hello() returned: 42`

**Actual on GitHub Actions:** `Aborted (core dumped)` (exit 134)

### Test from .NET

The crash also occurs when a .NET application loads the NativeAOT `.so` via `DllImport`.

## Crash analysis

The NativeAOT runtime inside the `.so` calls `pthread_setspecific` during initialization of the first exported function call. This fails on Azure VMs, causing an abort. The library imports `pthread_setspecific` but not `pthread_key_create` -- the key comes from a global that should have been initialized by `.init_array` constructors.

```
#0  __pthread_kill_implementation
#1  __GI_raise (sig=6)
#2  __GI_abort ()
#3  <NativeAOT runtime code> -- pthread_setspecific returned error -> abort
```

## CI workflow

The `.github/workflows/repro.yaml` tests a matrix of:
- **Runners:** `ubuntu-24.04`, `ubuntu-22.04`
- **.NET versions:** 9.0, 10.0
- **Docker container** (same Azure kernel but isolated userspace)

Each combination builds the NativeAOT `.so` and tests it from both C and .NET.

## Related

- [dotnet/runtimelab#268](https://github.com/dotnet/runtimelab/issues/268) -- similar `RuntimeInstance::GetThreadStore(this=0x0)` crash in the CoreRT era, fixed by PR #270
