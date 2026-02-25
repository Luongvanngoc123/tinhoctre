/**
 * SETUP - Tạo bảng trên Supabase
 * Chạy một lần: node setup.js
 */

const { createClient } = require('@supabase/supabase-js');
require('dotenv').config();

const supabase = createClient(
  process.env.SUPABASE_URL,
  process.env.SUPABASE_ANON_KEY
);

async function setup() {
  console.log('🔧 Đang tạo bảng trên Supabase...\n');

  // Supabase JS client không hỗ trợ chạy SQL trực tiếp qua anon key
  // Nên ta sẽ tạo bảng bằng cách INSERT thử, nếu lỗi thì hướng dẫn
  
  // Thử đọc bảng devices
  const { data, error } = await supabase.from('devices').select('*').limit(1);
  
  if (error && error.code === 'PGRST205') {
    console.log('❌ Bảng chưa được tạo trên Supabase!\n');
    console.log('📋 Hướng dẫn tạo bảng:');
    console.log('1. Truy cập: https://supabase.com/dashboard');
    console.log('2. Chọn project của bạn');
    console.log('3. Vào SQL Editor (biểu tượng ">_" bên trái)');
    console.log('4. Sao chép nội dung file schema.sql');
    console.log('5. Dán vào SQL Editor và nhấn "Run"\n');
    console.log('Hoặc dán SQL sau vào SQL Editor:\n');
    
    const fs = require('fs');
    const schema = fs.readFileSync('./schema.sql', 'utf-8');
    console.log(schema);
  } else if (error) {
    console.error('❌ Lỗi kết nối:', error.message);
  } else {
    console.log('✅ Bảng đã tồn tại! Hệ thống sẵn sàng.\n');
    console.log('Số thiết bị hiện có:', data.length);
  }
}

setup().catch(console.error);
