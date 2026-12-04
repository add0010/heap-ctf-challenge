#!/usr/bin/env bash
# check_env.sh — heap_note 题目环境体检
# 用法: bash check_env.sh
# 作用: 一次性判断当前 Linux 能否跑通 exp，并给出下一步建议

set -u

echo "======================================"
echo " heap_note 环境体检"
echo "======================================"

# ---------- 1. 操作系统 ----------
echo
echo "[1/5] 操作系统"
PRETTY=$(grep '^PRETTY_NAME=' /etc/os-release 2>/dev/null | cut -d'"' -f2)
echo "      ${PRETTY:-未知}"

WSL=0
if uname -r 2>/dev/null | grep -qi microsoft; then
    echo "      检测到 WSL 环境"
    WSL=1
fi

# ---------- 2. glibc ----------
echo
echo "[2/5] glibc 版本"
GLIBC_RAW=$(ldd --version 2>/dev/null | head -1)
echo "      ${GLIBC_RAW:-无法获取}"
GLIBC_VER=$(printf '%s' "$GLIBC_RAW" | grep -oE '[0-9]+\.[0-9]+$' | head -1)

# ---------- 3. 工具链 ----------
echo
echo "[3/5] 工具链"
MISSING=0
for cmd in gcc make python3 pip3 gdb git; do
    if command -v "$cmd" >/dev/null 2>&1; then
        printf '      [OK]      %s\n' "$cmd"
    else
        printf '      [MISSING] %s\n' "$cmd"
        MISSING=1
    fi
done

# ---------- 4. pwntools ----------
echo
echo "[4/5] pwntools"
PWN_OK=0
if python3 -c 'import pwn' >/dev/null 2>&1; then
    PWN_VER=$(python3 -c 'import pwn; print(pwn.__version__)' 2>/dev/null)
    echo "      [OK]      pwntools ${PWN_VER:-未知版本}"
    PWN_OK=1
else
    echo "      [MISSING] pwntools"
    MISSING=1
fi

# ---------- 5. __free_hook 符号 ----------
echo
echo "[5/5] __free_hook 符号"
if [ "$PWN_OK" -eq 1 ]; then
    HOOK_OFF=$(python3 - <<'PY' 2>/dev/null
from pwn import *
try:
    libc = ELF('/lib/x86_64-linux-gnu/libc.so.6', checksec=False)
    print(hex(libc.sym['__free_hook']) if '__free_hook' in libc.sym else 'NOT_FOUND')
except Exception:
    print('')
PY
)
    case "$HOOK_OFF" in
        NOT_FOUND) echo "      NOT_FOUND —— glibc 太新，无法劫持" ;;
        "")        echo "      无法检查（libc 路径可能不同）" ;;
        *)         echo "      [OK]      偏移 $HOOK_OFF" ;;
    esac
else
    echo "      跳过（pwntools 未安装）"
fi

# ---------- 结论 ----------
echo
echo "======================================"
echo " 结论"
echo "======================================"
if [ "$GLIBC_VER" = "2.31" ]; then
    echo " [PASS] glibc 2.31 —— 版本正确"
    if [ "$MISSING" -eq 0 ]; then
        echo " [PASS] 工具链齐全，可以开始："
        echo "        cd src && make"
        echo "        cd ../exp && python3 exp.py"
    else
        echo " [WARN] 缺少工具，先执行："
        echo "        sudo apt update"
        echo "        sudo apt install -y build-essential python3 python3-pip gdb git"
        echo "        pip3 install pwntools"
        echo "        若报 PEP 668，见 docs/Linux本地操作指南.md 第二节"
    fi
else
    echo " [FAIL] glibc 为 ${GLIBC_VER:-未知}，不是要求的 2.31"
    echo "        glibc 2.34+ 已移除 __free_hook，exp 无法运行。"
    echo "        处理方式见 docs/Linux本地操作指南.md 第三节。"
fi

if [ "$WSL" -eq 1 ]; then
    echo
    echo " [TIP] WSL 下建议把项目复制到家目录再操作，避免跨文件系统问题："
    echo "        cp -r /mnt/d/workspace/projects/python/benchs/heap-ctf-challenge ~/"
    echo "        cd ~/heap-ctf-challenge"
fi
echo
