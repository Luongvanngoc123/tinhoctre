/**
 * TELEGRAM - Gửi cảnh báo qua Telegram Bot
 */

require('dotenv').config();

const TELEGRAM_BOT_TOKEN = process.env.TELEGRAM_BOT_TOKEN;
const TELEGRAM_CHAT_ID = process.env.TELEGRAM_CHAT_ID;

function isTelegramConfigured() {
  return TELEGRAM_BOT_TOKEN && 
         TELEGRAM_CHAT_ID && 
         TELEGRAM_BOT_TOKEN !== 'YOUR_BOT_TOKEN' &&
         TELEGRAM_CHAT_ID !== 'YOUR_CHAT_ID';
}

/**
 * Gửi tin nhắn qua Telegram
 */
async function sendTelegramMessage(message) {
  if (!isTelegramConfigured()) {
    console.log('⚠️ Telegram chưa được cấu hình, bỏ qua gửi tin nhắn');
    return null;
  }

  const url = `https://api.telegram.org/bot${TELEGRAM_BOT_TOKEN}/sendMessage`;
  
  try {
    const response = await fetch(url, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        chat_id: TELEGRAM_CHAT_ID,
        text: message,
        parse_mode: 'HTML'
      })
    });

    const data = await response.json();
    
    if (data.ok) {
      console.log('📨 Đã gửi cảnh báo Telegram');
      return data;
    } else {
      console.error('❌ Lỗi gửi Telegram:', data.description);
      return null;
    }
  } catch (error) {
    console.error('❌ Lỗi kết nối Telegram:', error.message);
    return null;
  }
}

/**
 * Gửi cảnh báo phát hiện khói
 */
async function sendSmokeAlert(deviceName, location, smokeLevel, temperature, humidity) {
  const now = new Date().toLocaleString('vi-VN', { timeZone: 'Asia/Ho_Chi_Minh' });
  
  const message = 
    `🚨 <b>CẢNH BÁO PHÁT HIỆN KHÓI!</b> 🚨\n\n` +
    `📍 <b>Vị trí:</b> ${location}\n` +
    `📟 <b>Thiết bị:</b> ${deviceName}\n` +
    `💨 <b>Mức khói:</b> ${smokeLevel} / 4095\n` +
    `🌡️ <b>Nhiệt độ:</b> ${temperature}°C\n` +
    `💧 <b>Độ ẩm:</b> ${humidity}%\n` +
    `🕐 <b>Thời gian:</b> ${now}\n\n` +
    `⚠️ Vui lòng kiểm tra khu vực ngay!`;

  return sendTelegramMessage(message);
}

module.exports = {
  sendTelegramMessage,
  sendSmokeAlert,
  isTelegramConfigured
};
