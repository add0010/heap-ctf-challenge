# Linux 本地操作指南

适用于你**已经有一台 Linux**（物理机、虚拟机、WSL2 或别人的服务器）的情况。按顺序做即可，不用租云主机。

---

## 一、第一步：环境体检

把整个项目放到 Linux 上，在**项目根目录**执行：

```bash
bash check_env.sh
```

脚本会检查系统版本、glibc、gcc/make/python3/gdb/git、pwntools 和 `__free_hook` 符号，并直接给出结论：

- **`[PASS] glibc 2.31` + 工具齐全** → 跳到第四节编译运行。
- **`[PASS]` 但缺工具** → 做第二节。
- **`[FAIL] glibc 不是 2.31`** → 做第三节。

> 为什么卡 glibc 版本？本题利用链依赖 2.31 的两个特性：`__free_hook` 存在且可写（2.34+ 移除）、tcache 无 safe-linking（2.32+ 引入）。版本不对，exp 必然失败。

---

## 二、安装工具链（版本对但缺工具）

```bash
sudo apt update
sudo apt install -y build-essential python3 python3-pip gdb git
pip3 install pwntools -i https://pypi.tuna.tsinghua.edu.cn/simple
```

如果 `pip3 install pwntools` 报 `error: externally-managed-environment`（Python 3.12+ / Ubuntu 23.04+ 的 PEP 668 保护），用虚拟环境：

```bash
sudo apt install -y python3-venv python3-full
python3 -m venv ~/pwnenv
source ~/pwnenv/bin/activate
pip install pwntools -i https://pypi.tuna.tsinghua.edu.cn/simple
```

> 之后每次开新终端都要先 `source ~/pwnenv/bin/activate`。但如果你已经因为 PEP 668 走到这里，说明系统大概率也不是 20.04，建议先做第三节。

---

## 三、系统不是 Ubuntu 20.04 怎么办

按你手上的 Linux 类型选一条路：

### 情况 A：物理机 / 虚拟机是 Ubuntu 22.04 或 24.04

**方案 1（最稳）**：新装或重装 Ubuntu 20.04。用 VMware/VirtualBox 新建一个 20.04 虚拟机最省事，不影响现有系统。下载：https://releases.ubuntu.com/20.04/

**方案 2（最快）**：如果这台机器上装了 Docker，直接用容器跑 20.04：

```bash
docker run -it --rm -v "$PWD":/work ubuntu:20.04 bash
```

容器里执行：

```bash
apt update
DEBIAN_FRONTEND=noninteractive apt install -y build-essential python3 python3-pip gdb git
pip3 install pwntools -i https://pypi.tuna.tsinghua.edu.cn/simple
cd /work && bash check_env.sh
```

> **重要澄清**：之前发现的 `__free_hook` 只读问题**只出现在 Windows 上的 Docker Desktop（WSL2 后端）**。你现在的 Linux 如果是物理机或虚拟机，其上的原生 Docker 容器不存在该问题。不过最稳妥的仍是原生 20.04 系统。

**方案 3（无 root 权限）**：用 `debootstrap` 做 20.04 rootfs 再 chroot，属于进阶玩法，命令较多，仅在以上两种都不可行时考虑。

### 情况 B：WSL2 里的 Ubuntu 是 22.04 / 24.04

**先说结论：不用卸载旧系统。** WSL 支持多个发行版共存，直接装一个 20.04 出来用就行，零风险。只有你确定旧发行版再也用不上、且想清理磁盘时，才需要卸载。

在 **Windows 管理员 PowerShell** 中：

```powershell
wsl -l -v              # 看现有发行版名字和状态
wsl --list --online    # 看在线列表里有没有 Ubuntu-20.04
```

**如果列表里有 20.04**：

```powershell
wsl --install -d Ubuntu-20.04
```

**如果列表里没有**（2026 年 Ubuntu 官方下载页只提供 26.04，大概率没有），用手动导入 rootfs 的方式，已验证可用：

```powershell
Invoke-WebRequest `
  -Uri "https://cloud-images.ubuntu.com/releases/focal/release/ubuntu-20.04-server-cloudimg-amd64-root.tar.xz" `
  -OutFile "$env:USERPROFILE\Downloads\ubuntu2004-root.tar.xz"

wsl --import Ubuntu-20.04 D:\wsl\ubuntu20 "$env:USERPROFILE\Downloads\ubuntu2004-root.tar.xz" --version 2
wsl -d Ubuntu-20.04
```

`wsl --import` 默认以 root 登录，先创建普通用户（建议沿用旧系统里的用户名，比如 `add`）：

```bash
adduser add
```

按提示输入两遍密码，后面几项（Full Name / Room Number / 电话等）直接回车跳过，最后 `Y` 确认。这个密码同时也是以后 `sudo` 的密码。

**查看已有用户**：

```bash
cut -d: -f1 /etc/passwd                          # 列出所有用户名
awk -F: '$3>=1000 && $3<65534 {print $1}' /etc/passwd   # 只看普通用户
whoami                                           # 当前是谁
id                                               # 当前 UID/GID
```

**用户存在哪里**：账户信息在这个 WSL 发行版内部的 `/etc/passwd`、`/etc/shadow`、`/etc/group`，家目录是 `/home/add`。物理上它们都在 `D:\wsl\ubuntu20\ext4.vhdx` 这个虚拟硬盘里，与 Windows 账户和其他 WSL 发行版完全隔离。Windows 资源管理器地址栏输入 `\\wsl$\Ubuntu-20.04\home\` 可以直接看到。

**设为默认用户**（在 root 下执行）：

```bash
printf '[user]\ndefault=add\n' > /etc/wsl.conf
```

然后回到 PowerShell 执行 `wsl --shutdown`，再 `wsl -d Ubuntu-20.04`，就会直接以 `add` 登录。注意 `--import` 导入的发行版没有 `ubuntu2004.exe` 这种启动器，所以**只能用 `/etc/wsl.conf` 这种方式**，不要用 `config --default-user` 命令。

**如果你坚持卸载旧发行版**（⚠️ 不可逆，会删掉该发行版内全部文件；项目在 D 盘 `/mnt/d` 不受影响）：

```powershell
wsl --shutdown                    # 先停掉所有 WSL
wsl --unregister Ubuntu-24.04     # 换成 wsl -l -v 里显示的实际名字
```

装好后在 20.04 里确认：

```bash
cat /etc/os-release | grep PRETTY_NAME   # 应为 Ubuntu 20.04
ldd --version | head -1                 # 应为 2.31
```

> ✅ **已实测通过（2026-12-04）**：原生 WSL2 + Ubuntu 20.04.6（glibc 2.31-0ubuntu9.18）上完整跑通利用链并拿到 shell。`__free_hook` 只读问题**只出现在 Windows Docker Desktop 的 WSL2 后端**，原生 WSL2 发行版不受影响。
>
> 该环境下 unsorted bin 实测偏移为 `0x1ecbe0`（Docker 镜像的 9.17 是 `0x1e6be0`），脚本已自动校准，无需手动修改常量。

### 情况 C：其他发行版（Debian 12、CentOS、Fedora 等）

优先用方案 A 的 Docker 容器；没有 Docker 就装一个 Ubuntu 20.04 虚拟机。不建议在 Debian 12 / CentOS Stream 上硬凑环境——glibc 版本和 pwntools 依赖都不合适。

---

## 四、部署项目并编译运行

### 4.1 放到家目录（WSL2 必做）

WSL2 里 Windows 磁盘挂在 `/mnt/`，跨文件系统会有性能和权限问题：

```bash
cp -r /mnt/d/workspace/projects/python/benchs/heap-ctf-challenge ~/
cd ~/heap-ctf-challenge
```

物理机/虚拟机直接用你放项目的路径即可。

### 4.2 换行符与执行权限

```bash
sudo apt install -y dos2unix          # 如未安装
dos2unix src/*.c exp/*.py check_env.sh
chmod +x check_env.sh exp/exp.py
```

> 我们的文件是 Linux 换行符，但这步能避免你后续编辑后出问题。

### 4.3 编译

```bash
cd src
make
./heap_note          # 手动跑一下，应该看到 1-5 菜单
```

`file heap_note` 应显示 `ELF 64-bit LSB executable, x86-64, ... not stripped`（题目故意保留符号，方便调试）。

### 4.4 跑 exp

```bash
cd ../exp
python3 exp.py
```

成功标志见 `docs/演示与讲解指南.md` 第三节，核心是出现：

```
[*] Switching to interactive mode
$ id
uid=0(root) gid=0(root) groups=0(root)
```

拿到 shell 后敲 `id`、`whoami` 展示效果，按 `Ctrl + C` 退出。

---

## 五、演示与讲解

直接按 **`docs/演示与讲解指南.md`** 的 7 幕脚本走。要点：

1. 先手动演示 UAF（删完还能 show），定位漏洞代码；
2. 再跑 exp，在 Step 1 / Step 2 日志处暂停讲解；
3. 最后进 shell 敲 `id`。

**演示前务必完整跑一遍**，确认环境正常。地址每次不同（ASLR），不要背数值。

---

## 六、调试与取证（选做，但很加分）

### 6.1 gdb 观察 UAF 现场

```bash
cd src
gdb -q ./heap_note
```

常用断点与命令：

```
b delete_note          # 在释放处断下
b *free+0              # 进入 free
run
p notes[0]             # 查看 Note 结构
x/8gx notes[0].ptr     # 查看 chunk 用户区（释放后是 fd/key）
```

释放前后对比 `notes[0].ptr` 指向的内容，能直观看到 tcache 写入的 `fd` 指针——这就是 UAF 读能泄露地址的原因。

### 6.2 保存演示证据

```bash
# 方式 1：保存 exp 完整输出
cd exp && python3 exp.py 2>&1 | tee exp_output.log

# 方式 2：录下整个终端会话
script -q -c "python3 exp.py" demo_session.log
```

把日志或截图留着，答辩时如果要证明"确实拿到了 shell"可以直接展示。

---

## 七、常见问题速查

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| `check_env.sh` 显示 glibc 不是 2.31 | 系统版本不对 | 回到第三节 |
| `pip3 install pwntools` 报 PEP 668 | Python 3.12+ | 用 venv，或换 20.04 |
| `make` 报 `stdio.h: No such file` | 缺 libc 开发头 | `sudo apt install build-essential` |
| `python3 exp.py` 报 `ModuleNotFoundError: pwn` | 没激活 venv 或没装 | `source ~/pwnenv/bin/activate` |
| exp 启动就报 `__free_hook` 不存在 | glibc ≥ 2.34 | 换 Ubuntu 20.04 |
| `libc base` 不页对齐 | 偏移不匹配 | 本地模式已自动实测校准；远程题才需改常量 |
| 第 4 幕 SIGSEGV | 用了 Docker Desktop | 换原生 Linux / 云主机 / 虚拟机 |
| exp 卡在读不出来 | `show()` 里误用了 `recvuntil(b'Content: ')` | 应直接 `recvn(8)`，脚本已修复 |
| 拿到 shell 但 `id` 被当菜单选项 | 发送太早 | `delete(6)` 后等 0.5 秒再发命令 |
| WSL 里编译很慢 / 权限异常 | 跨文件系统 | 复制到家目录 `~/` 再操作 |

---

## 八、演示后收尾

1. 保存 exp 输出日志或截图作为证明。
2. 代码 push 到 GitHub/Gitee/GitLab 留痕（课程要求，多次 commit 更好）。
3. 用 `bash pack.sh` 重新生成提交 ZIP，确认包含最新文件。
4. **截止时间：2026 年 12 月 10 日 23:55**，ZIP 不加密提交。
