---
title: 环境验证与排错
---

# 环境验证与排错

装完之后跑一遍验证，确认工具链、依赖、调试工具都能用；常见报错。

## 环境验证

#### 验证脚本

创建环境验证脚本 `scripts/verify_env.sh`：

```bash
#!/bin/bash
#
# IMX-Forge Environment Verification Script
#

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

PASS_COUNT=0
FAIL_COUNT=0
WARN_COUNT=0

check_pass() {
    echo -e "${GREEN}[PASS]${NC} $1"
    ((PASS_COUNT++))
}

check_fail() {
    echo -e "${RED}[FAIL]${NC} $1"
    ((FAIL_COUNT++))
}

check_warn() {
    echo -e "${YELLOW}[WARN]${NC} $1"
    ((WARN_COUNT++))
}

check_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

echo "========================================"
echo "IMX-Forge Environment Verification"
echo "========================================"
echo ""

# === System ===
check_info "Checking system..."

if [ -f /etc/os-release ]; then
    . /etc/os-release
    check_pass "OS: $PRETTY_NAME"
else
    check_warn "Cannot determine OS version"
fi

ARCH=$(uname -m)
if [ "$ARCH" = "x86_64" ]; then
    check_pass "Architecture: $ARCH"
else
    check_warn "Architecture: $ARCH (may not be fully supported)"
fi

# === Build Tools ===
check_info "Checking build tools...

for cmd in gcc g++ make; do
    if command -v $cmd &> /dev/null; then
        check_pass "$cmd: $(command -v $cmd)"
    else
        check_fail "$cmd: not found"
    fi
done

# === Cross Toolchain ===
check_info "Checking cross toolchain..."

if command -v arm-none-linux-gnueabihf-gcc &> /dev/null; then
    GCC_VERSION=$(arm-none-linux-gnueabihf-gcc --version | head -n1)
    check_pass "Cross compiler: $GCC_VERSION"
else
    check_fail "Cross compiler: arm-none-linux-gnueabihf-gcc not found"
fi

for tool in arm-none-linux-gnueabihf-ld arm-none-linux-gnueabihf-objcopy arm-none-linux-gnueabihf-objdump; do
    if command -v $tool &> /dev/null; then
        check_pass "$tool: found"
    else
        check_fail "$tool: not found"
    fi
done

# === Kernel Build Tools ===
check_info "Checking kernel build tools..."

for cmd in bc bison flex dtc; do
    if command -v $cmd &> /dev/null; then
        check_pass "$cmd: $(command -v $cmd)"
    else
        check_fail "$cmd: not found"
    fi
done

# === Libraries ===
check_info "Checking libraries..."

for lib in libssl-dev libncurses-dev; do
    if dpkg -s $lib &> /dev/null; then
        check_pass "$lib: installed"
    else
        check_fail "$lib: not installed"
    fi
done

# === Python ===
check_info "Checking Python..."

if command -v python3 &> /dev/null; then
    PYTHON_VERSION=$(python3 --version)
    check_pass "Python: $PYTHON_VERSION"
else
    check_fail "Python 3: not found"
fi

if python3 -c "import elftools" 2>/dev/null; then
    check_pass "pyelftools: installed"
else
    check_warn "pyelftools: not installed (optional but recommended)"
fi

# === Git ===
check_info "Checking Git..."

if command -v git &> /dev/null; then
    GIT_VERSION=$(git --version)
    check_pass "Git: $GIT_VERSION"
else
    check_fail "Git: not found"
fi

if command -v git-lfs &> /dev/null; then
    check_pass "Git LFS: installed"
else
    check_warn "Git LFS: not installed (optional)"
fi

# === Serial Tools ===
check_info "Checking serial tools..."

for cmd in picocom minicom screen; do
    if command -v $cmd &> /dev/null; then
        check_pass "$cmd: installed"
    else
        check_warn "$cmd: not installed (optional)"
    fi
done

# === Network Debug Tools ===
check_info "Checking network debug tools..."

if systemctl is-active --quiet tftpd-hpa 2>/dev/null; then
    check_pass "TFTP server: running"
else
    check_warn "TFTP server: not running (optional)"
fi

if systemctl is-active --quiet nfs-server 2>/dev/null; then
    check_pass "NFS server: running"
else
    check_warn "NFS server: not running (optional)"
fi

# === Project Structure ===
check_info "Checking project structure..."

if [ -d "third_party/uboot-mainline" ]; then
    check_pass "U-Boot source: found"
else
    check_warn "U-Boot source: not found (run git submodule update)"
fi

if [ -d "third_party/linux_mainline" ]; then
    check_pass "Linux source: found"
else
    check_warn "Linux source: not found (run git submodule update)"
fi

if [ -d "third_party/busybox" ]; then
    check_pass "BusyBox source: found"
else
    check_warn "BusyBox source: not found (run git submodule update)"
fi

# === Summary ===
echo ""
echo "========================================"
echo "Verification Summary"
echo "========================================"
echo -e "${GREEN}Passed: $PASS_COUNT${NC}"
echo -e "${YELLOW}Warnings: $WARN_COUNT${NC}"
echo -e "${RED}Failed: $FAIL_COUNT${NC}"
echo ""

if [ $FAIL_COUNT -gt 0 ]; then
    echo "Please install missing dependencies before continuing."
    exit 1
else
    echo "Environment verification passed!"
    exit 0
fi
```

使用方法：

```bash
chmod +x scripts/verify_env.sh
./scripts/verify_env.sh
```

#### 检查清单

完成以下检查确认环境已正确配置：

- [ ] **操作系统**：Ubuntu 20.04+ / Debian 11+
- [ ] **编译工具**：gcc, g++, make 已安装
- [ ] **交叉工具链**：arm-none-linux-gnueabihf-gcc 可用
- [ ] **内核工具**：bc, bison, flex, dtc 已安装
- [ ] **开发库**：libssl-dev, libncurses-dev 已安装
- [ ] **Python**：python3 和 python3-pyelftools 已安装
- [ ] **版本控制**：git 和 git-lfs 已安装
- [ ] **串口工具**：picocom（或 minicom/screen）已安装
- [ ] **网络调试**：TFTP/NFS 已配置（可选）
- [ ] **VSCode**：推荐插件已安装
- [ ] **项目代码**：子模块已更新

#### 快速验证命令

```bash
# 一键验证所有关键组件
echo "=== Quick Environment Check ===" && \
arm-none-linux-gnueabihf-gcc --version && \
dtc --version && \
git --version && \
python3 --version && \
echo "=== All critical tools present ==="
```

---

## 相关文档

- [环境搭建总览](./index.md)
- [排错](./04_troubleshooting.md)
