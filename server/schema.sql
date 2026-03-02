-- =============================================
-- SCHEMA CHO HỆ THỐNG PHÁT HIỆN HÚT THUỐC
-- Chạy trong Supabase SQL Editor
-- =============================================

-- Bảng thiết bị
CREATE TABLE IF NOT EXISTS devices (
  id UUID DEFAULT gen_random_uuid() PRIMARY KEY,
  token VARCHAR(255) UNIQUE NOT NULL,
  name VARCHAR(255) DEFAULT 'ESP32 Device',
  location VARCHAR(255) DEFAULT 'Chưa xác định',
  is_active BOOLEAN DEFAULT true,
  last_seen TIMESTAMPTZ DEFAULT NULL,
  created_at TIMESTAMPTZ DEFAULT NOW()
);

-- Bảng dữ liệu cảm biến
CREATE TABLE IF NOT EXISTS sensor_data (
  id BIGSERIAL PRIMARY KEY,
  device_id UUID REFERENCES devices(id) ON DELETE CASCADE,
  temperature REAL,
  humidity REAL,
  smoke_level INTEGER,
  smoke_detected BOOLEAN DEFAULT false,
  created_at TIMESTAMPTZ DEFAULT NOW()
);

-- Bảng cảnh báo
CREATE TABLE IF NOT EXISTS alerts (
  id BIGSERIAL PRIMARY KEY,
  device_id UUID REFERENCES devices(id) ON DELETE CASCADE,
  smoke_level INTEGER,
  temperature REAL,
  humidity REAL,
  message TEXT,
  acknowledged BOOLEAN DEFAULT false,
  created_at TIMESTAMPTZ DEFAULT NOW()
);

-- Index để truy vấn nhanh
CREATE INDEX IF NOT EXISTS idx_sensor_data_device_id ON sensor_data(device_id);
CREATE INDEX IF NOT EXISTS idx_sensor_data_created_at ON sensor_data(created_at DESC);
CREATE INDEX IF NOT EXISTS idx_alerts_device_id ON alerts(device_id);
CREATE INDEX IF NOT EXISTS idx_alerts_created_at ON alerts(created_at DESC);

-- Bật Row Level Security (RLS) 
ALTER TABLE devices ENABLE ROW LEVEL SECURITY;
ALTER TABLE sensor_data ENABLE ROW LEVEL SECURITY;
ALTER TABLE alerts ENABLE ROW LEVEL SECURITY;

-- Policy cho phép anon key đọc/ghi (cho đơn giản trong dự án trường học)
CREATE POLICY "Allow all for devices" ON devices FOR ALL USING (true) WITH CHECK (true);
CREATE POLICY "Allow all for sensor_data" ON sensor_data FOR ALL USING (true) WITH CHECK (true);
CREATE POLICY "Allow all for alerts" ON alerts FOR ALL USING (true) WITH CHECK (true);
