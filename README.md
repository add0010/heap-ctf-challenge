# Heap Note v1.0 — 堆利用 CTF 赛题

> 软件与系统安全 · 实验 2B「出题」任务成果

## 题目信息

| 项目 | 内容 |
| --- | --- |
| 题名 | Heap Note v1.0 |
| 方向 | Pwn / Heap |
| 难度 | 中等 |
| 漏洞 | Use-After-Free（UAF） |
| 环境 | Ubuntu 20.04 x86_64 / glibc 2.31 |
| 目标 | 劫持 `__free_hook` 为 `system`，执行 `system("/bin/sh")` |

## 题面（给解题者）

```
这是一个简单的笔记管理程序，提供增、删、改、查四个功能。
你能拿到 shell 吗？

提示：
1. 注意 delete 之后指针的状态
2. glibc 2.31 的 tcache 没有 safe-linking
3. __free_hook 在 glibc 2.34 之前仍然可用

附件：heap_note（二进制）
环境：Ubuntu 20.04 / glibc 2.31
```

## 目录结构

```
heap-ctf-challenge/
├── README.md                  # 本文件
├── check_env.sh               # 环境体检脚本（一键判断系统能否跑通）
├── src/
│   ├── heap_note.c            # 题目源码（含 UAF 漏洞）
│   └── Makefile               # 编译脚本
├── exp/
│   └── exp.py                 # pwntools 利用脚本（含详细注释）
├── writeup/
│   └── Writeup.md             # 详细解析（漏洞原理 + 利用链 + 调试 + 修复）
├── docs/
│   ├── Linux本地操作指南.md   # 已有 Linux 的完整操作步骤（推荐先看）
│   ├── 环境搭建.md            # WSL2 / Docker 环境配置与排错
│   ├── 云开发机操作指南.md    # 租云主机完成演示的完整步骤
│   ├── 演示与讲解指南.md      # 课堂/答辩演示分幕脚本与预期输出
│   ├── 现场演示演讲稿.md      # 逐命令、逐输出的通俗讲解稿（可直接照念）
│   ├── Git与GitHub提交指南.md # 从 git init 到 GitHub push 的完整命令
│   └── 提交指南.md            # 作业提交与 Git 留痕指南
├── 王以恒_202628013229016_ex2B_report.pdf  # 正式实验报告（19 页）
├── 王以恒_202628013229016_EX2B/  # 按课程格式整理的最终提交目录
└── submit/                    # 最终提交的 ZIP 包目录（运行 pack.sh 生成）
```

## 快速开始

### 在 Ubuntu 20.04 / WSL2 中

```bash
# 0. 先体检：确认系统和工具链是否合格
bash check_env.sh

# 1. 安装依赖
sudo apt update
sudo apt install -y gcc make python3 python3-pip gdb
pip3 install pwntools

# 2. 编译题目
cd src
make
checksec --file=heap_note      # 可选：检查保护机制

# 3. 运行利用脚本
cd ../exp
python3 exp.py

# 4. 查看解析
cat ../writeup/Writeup.md
```

详细说明见 [`docs/环境搭建.md`](docs/环境搭建.md)。

**本地没有合适的 Linux 环境？** 可以租一台云主机（腾讯云/阿里云轻量应用服务器，镜像选 Ubuntu 20.04），按 [`docs/云开发机操作指南.md`](docs/云开发机操作指南.md) 操作即可，演示完销毁实例。演示流程与讲解话术见 [`docs/演示与讲解指南.md`](docs/演示与讲解指南.md)。

## 出题说明

### 漏洞设计

`delete_note()` 中 `free(notes[idx].ptr)` 后未将指针置 `NULL`，而 `edit_note()` 和 `show_note()` 仍通过该悬垂指针读写，形成 UAF。`add_note()` 中的"索引已占用"检查也依赖该指针，迫使选手必须通过 UAF 而非重新分配来利用。

### 利用链

```
UAF 读 unsorted bin fd → 泄露 libc 基址
        ↓
UAF 写 tcache fd → 投毒到 __free_hook
        ↓
两次 malloc 拿到 __free_hook 地址 → 写入 system
        ↓
free("/bin/sh") → system("/bin/sh") → getshell
```

### 教学目标

- 理解 chunk 释放后用户区被复用为链表指针
- 掌握 tcache 机制及 tcache poisoning 原理
- 理解 unsorted bin 泄露 libc 的计算方法
- 理解 `__free_hook` 的调用时机与劫持手法
- 建立从"内存错误"到"代码执行"的完整利用思维

## 提交

见 [`docs/提交指南.md`](docs/提交指南.md)。

**截止时间：2026 年 12 月 10 日 23:55**
要求：ZIP 格式（不要 rar/7z，不要加密），代码开源到 GitHub/Gitee/GitLab 并有完整记录。
