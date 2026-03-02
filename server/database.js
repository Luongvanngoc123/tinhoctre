/**
 * DATABASE - Kết nối Supabase
 * Quản lý thiết bị, dữ liệu cảm biến, cảnh báo
 */

const { createClient } = require("@supabase/supabase-js");
require("dotenv").config();

const supabase = createClient(
  process.env.SUPABASE_URL,
  process.env.SUPABASE_ANON_KEY,
);

// ===== THIẾT BỊ =====

async function getDeviceByToken(token) {
  const { data, error } = await supabase
    .from("devices")
    .select("*")
    .eq("token", token)
    .eq("is_active", true)
    .single();

  if (error) return null;
  
  // Cap nhat last_seen
  await supabase
    .from("devices")
    .update({ last_seen: new Date().toISOString() })
    .eq("id", data.id);
  
  return data;
}

async function getAllDevices() {
  const { data, error } = await supabase
    .from("devices")
    .select("*")
    .order("created_at", { ascending: false });

  if (error) throw error;
  return data;
}

async function createDevice(token, name, location) {
  const { data, error } = await supabase
    .from("devices")
    .insert({ token, name, location })
    .select()
    .single();

  if (error) throw error;
  return data;
}

async function deleteDevice(id) {
  const { error } = await supabase.from("devices").delete().eq("id", id);

  if (error) throw error;
}

async function toggleDevice(id, isActive) {
  const { data, error } = await supabase
    .from("devices")
    .update({ is_active: isActive })
    .eq("id", id)
    .select()
    .single();

  if (error) throw error;
  return data;
}

// ===== DỮ LIỆU CẢM BIẾN =====

async function insertSensorData(
  deviceId,
  temperature,
  humidity,
  smokeLevel,
  smokeDetected,
) {
  const { data, error } = await supabase
    .from("sensor_data")
    .insert({
      device_id: deviceId,
      temperature,
      humidity,
      smoke_level: smokeLevel,
      smoke_detected: smokeDetected,
    })
    .select()
    .single();

  if (error) throw error;
  return data;
}

async function getSensorData(deviceId, limit = 100) {
  let query = supabase
    .from("sensor_data")
    .select("*, devices(name, location)")
    .order("created_at", { ascending: false })
    .limit(limit);

  if (deviceId) {
    query = query.eq("device_id", deviceId);
  }

  const { data, error } = await query;
  if (error) throw error;
  return data;
}

async function getLatestSensorData(deviceId) {
  let query = supabase
    .from("sensor_data")
    .select("*, devices(name, location)")
    .order("created_at", { ascending: false })
    .limit(1);

  if (deviceId) {
    query = query.eq("device_id", deviceId);
  }

  const { data, error } = await query;
  if (error) throw error;
  return data[0] || null;
}

// ===== CẢNH BÁO =====

async function insertAlert(
  deviceId,
  smokeLevel,
  temperature,
  humidity,
  message,
) {
  const { data, error } = await supabase
    .from("alerts")
    .insert({
      device_id: deviceId,
      smoke_level: smokeLevel,
      temperature,
      humidity,
      message,
    })
    .select("*, devices(name, location)")
    .single();

  if (error) throw error;
  return data;
}

async function getAlerts(limit = 50) {
  const { data, error } = await supabase
    .from("alerts")
    .select("*, devices(name, location)")
    .order("created_at", { ascending: false })
    .limit(limit);

  if (error) throw error;
  return data;
}

async function acknowledgeAlert(id) {
  const { data, error } = await supabase
    .from("alerts")
    .update({ acknowledged: true })
    .eq("id", id)
    .select()
    .single();

  if (error) throw error;
  return data;
}

module.exports = {
  supabase,
  getDeviceByToken,
  getAllDevices,
  createDevice,
  deleteDevice,
  toggleDevice,
  insertSensorData,
  getSensorData,
  getLatestSensorData,
  insertAlert,
  getAlerts,
  acknowledgeAlert,
};
