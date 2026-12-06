# SWIMD

A fuzzy search Neovim plugin. It supports searching in git repositories and the file system. It uses the Smith-Waterman algorithm with [Inter-sequence Parallelization](https://pmc.ncbi.nlm.nih.gov/articles/PMC8419822/#Sec13), it supports SSE2, AVX2, and AVX-512 instruction sets on x86_64 Linux and Windows.

It's inspired by [frizbee](https://github.com/saghen/frizbee) but written completely from scratch in C. It overcomes the original bucketing problem in `frizbee` by preserving index (buckets) between scans.

Before scoring, a SIMD-accelerated prefilter drops any haystack string that doesn't contain enough of the needle's characters. A string passes if it contains at least about 30% of them.

<img width="2271" height="1221" alt="image" src="https://github.com/user-attachments/assets/faae0177-4030-4865-a2a8-5b3a386527aa" />

## Benchmark

Swimd version: `0.0.25 (4e77777)`, fzf version: `0.75.0 (c7bf2b8e)`.

Tested on the official [Chromium repository](https://github.com/chromium/chromium) at commit `d467e30b91`.

**System:** Intel Core Ultra 7 258V, 8 CPUs, x86_64, Linux, 7.3.6-arch1-2.

**CLI commands**
```bash
swimd -n linux -bench 10000
fzf --filter linux --bench 10s
```

| Tool | Iterations | Average | Min | Max | Ingestion* |
|---|---:|---:|---:|---:|---:|
| swimd | 2,269 | 4.27 ms | 3.49 ms | 7.03 ms | 310.69 ms |
| fzf | 452 | 22.16 ms | 18.39 ms | 35.06 ms | 343.58 ms |

<sub>* "Ingestion" is a pretty vague metric. In swimd it refers to the time elapsed from program startup through reading the file tree and building indexes until the first query can be run.</sub>

## Installation

### lazy.nvim:
```lua
{
    "Irdis/swimd",
    dependencies = 'kyazdani42/nvim-web-devicons',
    config = function()
        require('swimd-lua').setup();
    end,
    keys = {
        { "<Leader>ff", function() require('swimd-lua').open_picker_git() end },
        { "<Leader>fF", function() require('swimd-lua').open_picker_files() end },
        { "<Leader>fl", function() require('swimd-lua').i_feel_lucky_git(vim.fn.expand('<cword>')) end },
        { "<Leader>fL", function() require('swimd-lua').i_feel_lucky_files(vim.fn.expand('<cword>')) end },
        { "<Leader>fr", function() require('swimd-lua').refresh() end }
    }
}
```
## Features

1. **Git integration** — searches Git repositories while respecting `.gitignore`.
2. **File system watcher** — tracks directory changes and automatically updates the file list as files are added, removed, or renamed.
3. **"I feel lucky"** — instantly opens the first matching file.

