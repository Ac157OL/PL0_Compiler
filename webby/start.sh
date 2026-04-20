#!/bin/bash

echo "╔═══════════════════════════════════════════════╗"
echo "║     PL/0 Web IDE - 快速启动脚本              ║"
echo "╚═══════════════════════════════════════════════╝"
echo ""

# 检查 node 是否安装
if ! command -v node &> /dev/null; then
    echo "❌ Node.js 未安装，请先安装 Node.js"
    exit 1
fi

echo "✓ Node.js 版本: $(node -v)"
echo "✓ npm 版本: $(npm -v)"
echo ""

# 检查 PL/0 编译器和解释器
if [ ! -f "../pl0/pl0" ]; then
    echo "❌ 找不到 PL/0 编译器: ../pl0/pl0"
    exit 1
fi

if [ ! -f "../pl0/interpreter" ]; then
    echo "❌ 找不到 PL/0 解释器: ../pl0/interpreter"
    exit 1
fi

echo "✓ PL/0 编译器和解释器已就绪"
echo ""

# 确保可执行权限
chmod +x ../pl0/pl0
chmod +x ../pl0/interpreter

# 安装依赖（如果需要）
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "📦 检查依赖..."

if [ ! -d "node_modules" ]; then
    echo "正在安装前端依赖..."
    npm install
fi

if [ ! -d "server/node_modules" ]; then
    echo "正在安装后端依赖..."
    cd server && npm install && cd ..
fi

echo "✓ 所有依赖已安装"
echo ""

# 启动服务
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "🚀 启动服务..."
echo ""
echo "后端: http://localhost:3000"
echo "前端: http://localhost:5173"
echo ""
echo "按 Ctrl+C 停止所有服务"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo ""

# 使用 trap 确保子进程被清理
trap 'kill $(jobs -p) 2>/dev/null' EXIT

# 启动后端 (后台)
cd server
npm start &
BACKEND_PID=$!
cd ..

# 等待后端启动
echo "⏳ 等待后端启动..."
sleep 3

# 检查后端是否成功启动
if ! kill -0 $BACKEND_PID 2>/dev/null; then
    echo "❌ 后端启动失败"
    exit 1
fi

echo "✓ 后端已启动"

# 启动前端 (前台)
echo "✓ 正在启动前端..."
npm run dev

# 当前端退出时，清理后端进程
wait
