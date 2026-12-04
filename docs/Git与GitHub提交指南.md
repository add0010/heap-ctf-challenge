# Git 与 GitHub 提交指南

> 课程要求：所有代码必须开源，GitHub / Gitee / GitLab 有完整记录。
> 本指南以 GitHub 为例，给出从零到完成的全部命令。

---

## 一、总体思路

需要把项目代码放到一个 Git 仓库并推送到 GitHub，形成**可查的提交记录**。课程要求"完整记录"，建议分 3 次以上提交，而不是一次性全部 push。

最终结构（与你下载的 ZIP 对应）：

```
王以恒_202628013229016_EX2B/
├── 王以恒_202628013229016_ex2B_src/     # 源码文件夹
│   ├── heap_note.c
│   ├── Makefile
│   ├── exp.py
│   ├── check_env.sh
│   └── README.md
├── 王以恒_202628013229016_ex2B_play.mp4 # 演示视频
└── 王以恒_202628013229016_ex2B_report.pdf # 报告
```

---

## 二、准备工作（一次性）

### 1. 安装 Git

Windows 上检查是否已安装：

```powershell
git --version
```

若未安装，到 https://git-scm.com/download/win 下载安装，全程默认选项即可。

### 2. 配置用户名和邮箱

```bash
git config --global user.name "王以恒"
git config --global user.email "你的邮箱@example.com"
```

> 邮箱要用你注册 GitHub 的邮箱。

---

## 三、在 GitHub 上创建仓库

1. 打开 https://github.com 登录（没有账号先注册）。
2. 点右上角 `+` → `New repository`。
3. 填写：
   - Repository name：`heap-note-ctf-challenge`（可自定）
   - Description：`Experiment 2B - Heap exploitation CTF challenge design`
   - 选 **Public**（课程要求"开源"；若担心被抄袭，可先 Private，提交作业后再改 Public）
   - **不要**勾选 "Initialize this repository with a README"（本地已有文件，避免冲突）
4. 点 `Create repository`。
5. 创建后会看到一段类似下面的地址，复制备用：

```
https://github.com/你的用户名/heap-note-ctf-challenge.git
```

---

## 四、本地初始化并推送（Windows PowerShell / Git Bash）

假设你把项目放在 `D:\workspace\projects\python\benchs\heap-ctf-challenge`。

### 步骤 1：进入目录并初始化

> **路径写法**：Git Bash 用 `/d/workspace/...`；**PowerShell 用 `D:\workspace\...`**。下文命令在两种终端都能跑，只有 `cd` 这一行需按终端改写。

```bash
# PowerShell:
cd D:\workspace\projects\python\benchs\heap-ctf-challenge
# Git Bash:
# cd /d/workspace/projects/python/benchs/heap-ctf-challenge
git init
git status
```

### 步骤 2：第一次提交——题目源码

```bash
git add src/heap_note.c src/Makefile README.md
git commit -m "Add heap note challenge source with UAF vulnerability"
```

### 步骤 3：第二次提交——利用脚本

```bash
git add exp/exp.py
git commit -m "Add pwntools exploit: unsorted bin leak + tcache poisoning"
```

### 步骤 4：第三次提交——文档与报告

```bash
git add writeup/ docs/ check_env.sh "王以恒_202628013229016_ex2B_report.pdf"
git commit -m "Add detailed writeup, demo guide and lab report"
```

### 步骤 5：关联远程仓库并推送

```bash
git remote add origin https://github.com/你的用户名/heap-note-ctf-challenge.git
git branch -M main
git push -u origin main
```

首次推送会弹出 GitHub 登录窗口，用浏览器完成授权即可。

### 步骤 6：验证

刷新 GitHub 仓库页面，应能看到全部文件和 3 条提交记录。

---

## 五、如果 push 时报错

### 报错 1：`remote: Repository not found` 或 403

- 检查仓库地址是否写错；
- 若仓库是 Private 且用 HTTPS，需配置 Personal Access Token：
  GitHub → Settings → Developer settings → Personal access tokens → Tokens (classic) → Generate new token，勾选 `repo`，生成后把密码换成 token。

### 报错 2：`failed to push some refs` / `Updates were rejected`

远程仓库有本地没有的文件（比如创建时勾了 README）。先拉取再推：

```bash
git pull origin main --allow-unrelated-histories
git push -u origin main
```

### 报错 3：中文文件名乱码

Git 默认可能对中文文件名转义。设置：

```bash
git config --global core.quotepath false
```

### 报错 4：想撤销某次提交

```bash
git log --oneline                 # 查看提交号
git reset --soft HEAD~1           # 撤销最近一次提交但保留文件
```

---

## 六、日常更新流程（以后改了文件）

```bash
git add .                                   # 添加所有改动
git commit -m "Update report and demo guide"
git push                                    # 推送到 GitHub
```

---

## 七、用 Gitee / GitLab 代替（可选）

国内访问 GitHub 慢的话可以用 Gitee：

1. 打开 https://gitee.com → 新建仓库；
2. 仓库地址换成 `https://gitee.com/你的用户名/仓库名.git`；
3. 其余命令完全相同（第 5 步的 origin 换成 Gitee 地址）。

课程说明允许 GitHub / Gitee / GitLab 三选一，效果相同。

---

## 八、提交作业前的核对清单

- [ ] GitHub 仓库已创建，代码已 push
- [ ] 至少有 3 条 commit 记录（能看出开发过程）
- [ ] 仓库包含：源码、exp、writeup、报告、演示视频
- [ ] ZIP 包已生成且不加密
- [ ] ZIP 内文件夹与文件命名符合 `王以恒_202628013229016_ex2B_*` 格式
- [ ] 截止时间：2026 年 12 月 10 日 23:55
