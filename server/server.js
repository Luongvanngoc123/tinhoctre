/**
 * SERVER CHÍNH - Hệ Thống Phát Hiện Hút Thuốc
 * Express API + WebSocket
 */

const express = require('express');
const cors = require('cors');
const { WebSocketServer } = require('ws');
const { v4: uuidv4 } = require('uuid');
const path = require('path');
require('dotenv').config();

const db = require('./database');
const telegram = require('./telegram');

const app = express();
const PORT = process.env.PORT || 3000;

// Middleware
app.use(cors());
app.use(express.json());
app.use(express.static(path.join(__dirname, 'public')));

// WebSocket clients
let wsClients = [];

// ===== BROADCAST QUA WEBSOCKET =====
function broadcast(type, data) {
  const message = JSON.stringify({ type, data });
  wsClients.forEach(client => {
    if (client.readyState === 1) { // OPEN
      client.send(message);
    }
  });
}

// ===== API: XÁC THỰC =====
app.post('/api/auth', async (req, res) => {
  try {
    const { token } = req.body;
    if (!token) {
      return res.status(400).json({ error: 'Thiếu token' });
    }

    const device = await db.getDeviceByToken(token);
    if (!device) {
      return res.status(401).json({ error: 'Token không hợp lệ hoặc thiết bị bị vô hiệu hóa' });
    }

    console.log(`✅ Thiết bị "${device.name}" đã xác thực (${device.location})`);
    res.json({ success: true, device: { id: device.id, name: device.name, location: device.location } });
  } catch (error) {
    console.error('❌ Lỗi xác thực:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

// ===== API: NHẬN DỮ LIỆU CẢM BIẾN =====
app.post('/api/data', async (req, res) => {
  try {
    // Lấy token từ header Authorization
    const authHeader = req.headers.authorization;
    if (!authHeader || !authHeader.startsWith('Bearer ')) {
      return res.status(401).json({ error: 'Thiếu token xác thực' });
    }

    const token = authHeader.split(' ')[1];
    const device = await db.getDeviceByToken(token);
    if (!device) {
      return res.status(401).json({ error: 'Token không hợp lệ' });
    }

    const { temperature, humidity, smoke_level, smoke_detected } = req.body;

    // Lưu dữ liệu vào Supabase
    const sensorData = await db.insertSensorData(
      device.id, temperature, humidity, smoke_level, smoke_detected
    );

    // Broadcast qua WebSocket
    broadcast('sensor_data', {
      ...sensorData,
      device_name: device.name,
      device_location: device.location
    });

    // Nếu phát hiện khói → tạo cảnh báo + gửi Telegram
    if (smoke_detected) {
      const alertMessage = `Phát hiện khói tại ${device.location} (${device.name}) - Mức: ${smoke_level}`;
      
      const alert = await db.insertAlert(
        device.id, smoke_level, temperature, humidity, alertMessage
      );

      // Broadcast cảnh báo
      broadcast('alert', alert);

      // Gửi Telegram
      await telegram.sendSmokeAlert(
        device.name, device.location, smoke_level, temperature, humidity
      );

      console.log(`🚨 CẢNH BÁO: ${alertMessage}`);
    }

    res.status(201).json({ success: true });
  } catch (error) {
    console.error('❌ Lỗi nhận dữ liệu:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

// ===== API: LẤY DỮ LIỆU LỊCH SỬ =====
app.get('/api/data', async (req, res) => {
  try {
    const { device_id, limit } = req.query;
    const data = await db.getSensorData(device_id, parseInt(limit) || 100);
    res.json(data);
  } catch (error) {
    console.error('❌ Lỗi truy vấn dữ liệu:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

// ===== API: DỮ LIỆU MỚI NHẤT =====
app.get('/api/data/latest', async (req, res) => {
  try {
    const { device_id } = req.query;
    const data = await db.getLatestSensorData(device_id);
    res.json(data);
  } catch (error) {
    console.error('❌ Lỗi:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

// ===== API: QUẢN LÝ THIẾT BỊ & TOKEN =====
app.get('/api/devices', async (req, res) => {
  try {
    const devices = await db.getAllDevices();
    res.json(devices);
  } catch (error) {
    console.error('❌ Lỗi:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

app.post('/api/devices', async (req, res) => {
  try {
    const { name, location } = req.body;
    const token = uuidv4();
    const device = await db.createDevice(token, name || 'ESP32 Device', location || 'Chưa xác định');
    console.log(`📟 Thiết bị mới: "${device.name}" - Token: ${device.token}`);
    res.status(201).json(device);
  } catch (error) {
    console.error('❌ Lỗi tạo thiết bị:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

app.delete('/api/devices/:id', async (req, res) => {
  try {
    await db.deleteDevice(req.params.id);
    res.json({ success: true });
  } catch (error) {
    console.error('❌ Lỗi xóa thiết bị:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

app.patch('/api/devices/:id/toggle', async (req, res) => {
  try {
    const { is_active } = req.body;
    const device = await db.toggleDevice(req.params.id, is_active);
    res.json(device);
  } catch (error) {
    console.error('❌ Lỗi:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

// ===== API: CẢNH BÁO =====
app.get('/api/alerts', async (req, res) => {
  try {
    const { limit } = req.query;
    const alerts = await db.getAlerts(parseInt(limit) || 50);
    res.json(alerts);
  } catch (error) {
    console.error('❌ Lỗi:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

app.patch('/api/alerts/:id/acknowledge', async (req, res) => {
  try {
    const alert = await db.acknowledgeAlert(req.params.id);
    res.json(alert);
  } catch (error) {
    console.error('❌ Lỗi:', error);
    res.status(500).json({ error: 'Lỗi server' });
  }
});

// ===== API: TRẠNG THÁI HỆ THỐNG =====
app.get('/api/status', (req, res) => {
  res.json({
    status: 'online',
    uptime: process.uptime(),
    wsClients: wsClients.length,
    telegram: telegram.isTelegramConfigured()
  });
});

// ===== KHỞI ĐỘNG SERVER =====
const server = app.listen(PORT, () => {
  console.log();
  console.log('╔══════════════════════════════════════════╗');
  console.log('║  HỆ THỐNG PHÁT HIỆN HÚT THUỐC          ║');
  console.log('║  Server đang chạy                        ║');
  console.log('╚══════════════════════════════════════════╝');
  console.log();
  console.log(`🌐 Dashboard: http://localhost:${PORT}`);
  console.log(`📡 API:       http://localhost:${PORT}/api`);
  console.log(`📨 Telegram:  ${telegram.isTelegramConfigured() ? '✅ Đã cấu hình' : '❌ Chưa cấu hình'}`);
  console.log();
});

// ===== WEBSOCKET SERVER =====
const wss = new WebSocketServer({ server });

wss.on('connection', (ws) => {
  wsClients.push(ws);
  console.log(`🔌 WebSocket client kết nối (${wsClients.length} clients)`);

  ws.on('close', () => {
    wsClients = wsClients.filter(c => c !== ws);
    console.log(`🔌 WebSocket client ngắt kết nối (${wsClients.length} clients)`);
  });

  // Gửi trạng thái ban đầu
  ws.send(JSON.stringify({ type: 'connected', data: { message: 'Kết nối thành công' } }));
});
