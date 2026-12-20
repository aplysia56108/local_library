# Comment-triggered A/B benchmark

After merging, create a dedicated issue and set repository Actions variable `BENCHMARK_COMMAND_ISSUE` to its issue number (Settings > Secrets and variables > Actions > Variables). Until configured the job is disabled. Only the repository owner's numeric user ID can trigger it; bot identities and other collaborators are rejected. Verify the connector posts as the owner before relying on it.

Post a new comment (not a code fence):

```text
/benchmark
base: main
dev: refactor/bplustree-reference-based-api
target: all
cap: all
runs: 5
```

Options match the manual A/B workflow. Ref names are restricted to ASCII letters, digits, dots, underscores, slashes and hyphens, beginning with an alphanumeric character. Full lowercase commit SHAs are accepted. Results are uploaded as benchmark-ab-results. Successful comparisons whose base is the workflow main commit publish improvements in a separate write-enabled runner. Candidate JSON is validated and merged without replacing or deleting existing records. Manual workflow is unchanged. The benchmark executes selected C++ code on a GitHub-hosted runner with read-only repository permissions and no persisted checkout credentials or explicitly supplied secrets; this is not a sandbox for arbitrary untrusted code. Only use trusted refs. The public repository can be fetched without credentials. Invalid commands fail before comparison. Runs are serialized and limited to 180 minutes.

## Comment-triggered Linux tests

Use the same issue and owner-only authorization:

```text
/test
ref: refactor/bplustree-reference-based-api
```

A full lowercase commit SHA is also accepted. The ref is resolved once and both existing Linux test jobs use that exact commit. Tests retain assertions and GCC 15.2, and run independently of benchmark concurrency. No checkout credentials are persisted. Only use trusted refs; selected test code executes on GitHub-hosted runners. Existing pull request and manual triggers remain available.

## Assembly comparison

```text
/assembly
base: main
dev: refactor/bplustree-reference-based-api
target: btree/segtree/erase
cap: 64
```

Select one exact benchmark operation; cap accepts 8, 16, 32, 64 or all. Uses main benchmark sources and the same GCC 15.2 optimization flags as A/B. The assembly-comparison artifact contains assembly, inline reports, optimized IR, symbol sizes, disassembly and raw diffs. Summary lists the largest symbol-size changes (not runtime measurements). Owner-only, read-only, no persisted credentials, no benchmark-records updates.
