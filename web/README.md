# 篮球计分器 Web 系统

## 目录结构

- `backend/` — Python FastAPI 后端（串口监听 + MySQL + Qwen 讲解）
- `frontend/` — Vue3 前端（实时大屏 + 图表 + AI 讲解）

## 启动步骤

### 1. 数据库

```bash
mysql -u root -p < ../datebase/schema.sql
```

### 2. 后端

```bash
cd backend
copy .env.example .env
# 编辑 .env：DATABASE_URL、SERIAL_PORT、DASHSCOPE_API_KEY
pip install -r requirements.txt
uvicorn app.main:app --reload --host 0.0.0.0 --port 8000
```

### 3. 前端

```bash
cd frontend
npm install
npm run dev
```

浏览器访问 http://localhost:5173

## 通讯说明

- 硬件 STM32 经 USB 转串口连接 PC
- 后端 **只监听** COM 口，不向硬件发送指令
- Web 系统 **仅展示**，计分操作使用实体按键

## 环境变量

见 `backend/.env.example`
