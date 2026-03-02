/**
 * DASHBOARD JS - Hệ Thống Phát Hiện Hút Thuốc
 * WebSocket real-time, Chart.js, quản lý thiết bị
 */

// ===== CẤU HÌNH =====
const API_BASE = window.location.origin;
const WS_URL = `${window.location.protocol === 'https:' ? 'wss' : 'ws'}://${window.location.host}`;

// ===== BIẾN TOÀN CỤC =====
let ws = null;
let tempHumidityChart = null;
let smokeChart = null;
let chartData = { labels: [], temp: [], humidity: [], smoke: [] };
const MAX_CHART_POINTS = 50;
let unacknowledgedAlerts = 0;

// ===== KHỞI ĐỘNG =====
document.addEventListener('DOMContentLoaded', () => {
  initCharts();
  connectWebSocket();
  loadDevices();
  loadAlerts();
  loadHistoricalData();
});

// ===== WEBSOCKET =====
function connectWebSocket() {
  ws = new WebSocket(WS_URL);

  ws.onopen = () => {
    updateStatus('online', 'Đã kết nối');
    console.log('✅ WebSocket đã kết nối');
  };

  ws.onmessage = (event) => {
    const { type, data } = JSON.parse(event.data);

    switch (type) {
      case 'sensor_data':
        handleSensorData(data);
        break;
      case 'alert':
        handleAlert(data);
        break;
      case 'connected':
        console.log('📡', data.message);
        break;
    }
  };

  ws.onclose = () => {
    updateStatus('offline', 'Mất kết nối');
    console.log('❌ WebSocket ngắt kết nối, thử lại sau 3 giây...');
    setTimeout(connectWebSocket, 3000);
  };

  ws.onerror = (error) => {
    console.error('❌ WebSocket lỗi:', error);
  };
}

function updateStatus(status, text) {
  const dot = document.querySelector('.status-dot');
  const statusText = document.querySelector('.status-text');
  dot.className = `status-dot ${status}`;
  statusText.textContent = text;
}

// ===== XỬ LÝ DỮ LIỆU CẢM BIẾN =====
function handleSensorData(data) {
  // Cập nhật thẻ trực tiếp
  const temp = data.temperature != null && data.temperature >= 0 ? data.temperature.toFixed(1) : '--';
  const hum = data.humidity != null && data.humidity >= 0 ? data.humidity.toFixed(1) : '--';

  document.getElementById('liveTemp').textContent = temp;
  document.getElementById('liveHumidity').textContent = hum;
  document.getElementById('liveSmoke').textContent = data.smoke_level ?? '--';

  // Cập nhật trạng thái
  const statusCard = document.getElementById('smokeStatusCard');
  const statusIcon = statusCard.querySelector('.card-icon');
  const statusValue = document.getElementById('liveStatus');
  const deviceInfo = document.getElementById('liveDevice');

  if (data.smoke_detected) {
    statusCard.classList.add('danger');
    statusIcon.textContent = '🚨';
    statusValue.textContent = 'NGUY HIỂM';
    showAlertBanner(data.device_location || data.device_name || 'Không rõ');
  } else {
    statusCard.classList.remove('danger');
    statusIcon.textContent = '✅';
    statusValue.textContent = 'An Toàn';
  }

  deviceInfo.textContent = data.device_name ? `${data.device_name} - ${data.device_location}` : 'Đang nhận dữ liệu...';

  // Cập nhật biểu đồ
  const time = new Date(data.created_at).toLocaleTimeString('vi-VN');
  addChartData(time, data.temperature, data.humidity, data.smoke_level);
}

// ===== XỬ LÝ CẢNH BÁO =====
function handleAlert(data) {
  unacknowledgedAlerts++;
  document.getElementById('alertBadge').textContent = unacknowledgedAlerts;

  // Thêm vào bảng cảnh báo
  const tbody = document.getElementById('alertsBody');
  const emptyRow = tbody.querySelector('.empty-state');
  if (emptyRow) emptyRow.parentElement.remove();

  const row = createAlertRow(data);
  tbody.insertBefore(row, tbody.firstChild);

  // Phát âm thanh cảnh báo
  playAlertSound();
}

function showAlertBanner(location) {
  const banner = document.getElementById('alertBanner');
  document.getElementById('alertLocation').textContent = `📍 ${location}`;
  banner.classList.remove('hidden');
}

function dismissAlert() {
  document.getElementById('alertBanner').classList.add('hidden');
}

function playAlertSound() {
  try {
    const ctx = new (window.AudioContext || window.webkitAudioContext)();
    const osc = ctx.createOscillator();
    const gain = ctx.createGain();
    osc.connect(gain);
    gain.connect(ctx.destination);
    osc.frequency.value = 880;
    osc.type = 'sine';
    gain.gain.setValueAtTime(0.3, ctx.currentTime);
    gain.gain.exponentialRampToValueAtTime(0.01, ctx.currentTime + 0.5);
    osc.start(ctx.currentTime);
    osc.stop(ctx.currentTime + 0.5);
  } catch (e) {
    // Bỏ qua nếu AudioContext không khả dụng
  }
}

// ===== BIỂU ĐỒ =====

// Plugin vẽ đường crosshair khi hover
const crosshairPlugin = {
  id: 'crosshair',
  afterDraw(chart) {
    if (chart.tooltip?._active?.length) {
      const ctx = chart.ctx;
      const activePoint = chart.tooltip._active[0];
      const x = activePoint.element.x;
      const topY = chart.scales.y.top;
      const bottomY = chart.scales.y.bottom;

      ctx.save();
      ctx.beginPath();
      ctx.moveTo(x, topY);
      ctx.lineTo(x, bottomY);
      ctx.lineWidth = 1;
      ctx.strokeStyle = 'rgba(255, 255, 255, 0.15)';
      ctx.setLineDash([4, 4]);
      ctx.stroke();
      ctx.restore();
    }
  }
};

function initCharts() {
  const chartDefaults = {
    responsive: true,
    maintainAspectRatio: false,
    animation: { duration: 500 },
    interaction: {
      mode: 'index',        // Hiển thị tất cả dataset tại cùng index khi hover
      intersect: false       // Không cần hover chính xác lên điểm
    },
    scales: {
      x: {
        ticks: { color: '#64748b', maxRotation: 0, maxTicksLimit: 8, font: { size: 11 } },
        grid: { color: 'rgba(255,255,255,0.04)' }
      },
      y: {
        ticks: { color: '#64748b', font: { size: 11 } },
        grid: { color: 'rgba(255,255,255,0.04)' }
      }
    },
    plugins: {
      legend: { labels: { color: '#94a3b8', usePointStyle: true, padding: 16 } },
      tooltip: {
        enabled: true,
        backgroundColor: 'rgba(15, 23, 42, 0.95)',
        titleColor: '#f1f5f9',
        bodyColor: '#cbd5e1',
        titleFont: { size: 13, weight: '600' },
        bodyFont: { size: 13 },
        padding: 14,
        cornerRadius: 10,
        borderColor: 'rgba(255, 255, 255, 0.1)',
        borderWidth: 1,
        displayColors: true,
        boxWidth: 10,
        boxHeight: 10,
        boxPadding: 6,
        usePointStyle: true,
        caretSize: 6,
        caretPadding: 8
      }
    }
  };

  // Biểu đồ nhiệt độ & độ ẩm
  const ctx1 = document.getElementById('tempHumidityChart').getContext('2d');
  tempHumidityChart = new Chart(ctx1, {
    type: 'line',
    plugins: [crosshairPlugin],
    data: {
      labels: [],
      datasets: [
        {
          label: 'Nhiệt độ (°C)',
          data: [],
          borderColor: '#f59e0b',
          backgroundColor: 'rgba(245, 158, 11, 0.1)',
          fill: true,
          tension: 0.4,
          borderWidth: 2,
          pointRadius: 3,
          pointBackgroundColor: '#f59e0b',
          pointBorderColor: 'transparent',
          pointHoverRadius: 7,
          pointHoverBackgroundColor: '#f59e0b',
          pointHoverBorderColor: '#fff',
          pointHoverBorderWidth: 2
        },
        {
          label: 'Độ ẩm (%)',
          data: [],
          borderColor: '#06b6d4',
          backgroundColor: 'rgba(6, 182, 212, 0.1)',
          fill: true,
          tension: 0.4,
          borderWidth: 2,
          pointRadius: 3,
          pointBackgroundColor: '#06b6d4',
          pointBorderColor: 'transparent',
          pointHoverRadius: 7,
          pointHoverBackgroundColor: '#06b6d4',
          pointHoverBorderColor: '#fff',
          pointHoverBorderWidth: 2
        }
      ]
    },
    options: {
      ...chartDefaults,
      plugins: {
        ...chartDefaults.plugins,
        tooltip: {
          ...chartDefaults.plugins.tooltip,
          callbacks: {
            title: (items) => `🕐 ${items[0].label}`,
            label: (context) => {
              const val = context.parsed.y;
              if (val == null) return '';
              if (context.datasetIndex === 0) return ` 🌡️ Nhiệt độ: ${val.toFixed(1)} °C`;
              return ` 💧 Độ ẩm: ${val.toFixed(1)} %`;
            }
          }
        }
      }
    }
  });

  // Biểu đồ khói
  const ctx2 = document.getElementById('smokeChart').getContext('2d');
  smokeChart = new Chart(ctx2, {
    type: 'line',
    plugins: [crosshairPlugin],
    data: {
      labels: [],
      datasets: [
        {
          label: 'Mức khói',
          data: [],
          borderColor: '#8b5cf6',
          backgroundColor: 'rgba(139, 92, 246, 0.1)',
          fill: true,
          tension: 0.4,
          borderWidth: 2,
          pointRadius: 3,
          pointBackgroundColor: '#8b5cf6',
          pointBorderColor: 'transparent',
          pointHoverRadius: 7,
          pointHoverBackgroundColor: '#8b5cf6',
          pointHoverBorderColor: '#fff',
          pointHoverBorderWidth: 2
        }
      ]
    },
    options: {
      ...chartDefaults,
      scales: {
        ...chartDefaults.scales,
        y: { ...chartDefaults.scales.y, min: 0, max: 4095 }
      },
      plugins: {
        ...chartDefaults.plugins,
        tooltip: {
          ...chartDefaults.plugins.tooltip,
          callbacks: {
            title: (items) => `🕐 ${items[0].label}`,
            label: (context) => {
              const val = context.parsed.y;
              if (val == null) return '';
              const percent = ((val / 4095) * 100).toFixed(1);
              const status = val > 1000 ? '⚠️ NGUY HIỂM' : '✅ An toàn';
              return ` 💨 Mức khói: ${val} / 4095 (${percent}%) ${status}`;
            }
          }
        }
      }
    }
  });
}

function addChartData(label, temp, humidity, smoke) {
  // Thêm dữ liệu
  chartData.labels.push(label);
  chartData.temp.push(temp);
  chartData.humidity.push(humidity);
  chartData.smoke.push(smoke);

  // Giới hạn số điểm
  if (chartData.labels.length > MAX_CHART_POINTS) {
    chartData.labels.shift();
    chartData.temp.shift();
    chartData.humidity.shift();
    chartData.smoke.shift();
  }

  // Cập nhật biểu đồ nhiệt độ & độ ẩm
  tempHumidityChart.data.labels = [...chartData.labels];
  tempHumidityChart.data.datasets[0].data = [...chartData.temp];
  tempHumidityChart.data.datasets[1].data = [...chartData.humidity];
  tempHumidityChart.update('none');

  // Cập nhật biểu đồ khói
  smokeChart.data.labels = [...chartData.labels];
  smokeChart.data.datasets[0].data = [...chartData.smoke];
  smokeChart.update('none');
}

// ===== TẢI DỮ LIỆU LỊCH SỬ =====
async function loadHistoricalData() {
  try {
    const res = await fetch(`${API_BASE}/api/data?limit=50`);
    const data = await res.json();

    if (Array.isArray(data) && data.length > 0) {
      // Đảo ngược để hiển thị từ cũ đến mới
      data.reverse().forEach(item => {
        const time = new Date(item.created_at).toLocaleTimeString('vi-VN');
        addChartData(time, item.temperature, item.humidity, item.smoke_level);
      });

      // Cập nhật thẻ trực tiếp với dữ liệu mới nhất
      const latest = data[data.length - 1];
      handleSensorData({
        ...latest,
        device_name: latest.devices?.name,
        device_location: latest.devices?.location
      });
    }
  } catch (error) {
    console.error('Lỗi tải dữ liệu lịch sử:', error);
  }
}

// ===== QUẢN LÝ THIẾT BỊ =====
async function loadDevices() {
  try {
    const res = await fetch(`${API_BASE}/api/devices`);
    const devices = await res.json();
    renderDevices(devices);
  } catch (error) {
    console.error('Lỗi tải thiết bị:', error);
  }
}

function renderDevices(devices) {
  const tbody = document.getElementById('devicesBody');

  if (!devices || devices.length === 0) {
    tbody.innerHTML = '<tr><td colspan="6" class="empty-state">Chưa có thiết bị nào. Nhấn "Thêm Thiết Bị" để bắt đầu.</td></tr>';
    return;
  }

  tbody.innerHTML = devices.map(d => `
    <tr>
      <td><strong>${escapeHtml(d.name)}</strong></td>
      <td>${escapeHtml(d.location)}</td>
      <td>
        <span class="token-cell" title="Nhấn để sao chép" onclick="copyToClipboard('${d.token}')">
          ${d.token.substring(0, 8)}...
        </span>
      </td>
      <td>
        <span class="status-badge ${(() => {
          if (!d.is_active) return 'inactive';
          if (!d.last_seen) return 'inactive';
          const ago = (Date.now() - new Date(d.last_seen).getTime()) / 1000;
          return ago < 60 ? 'active' : 'inactive';
        })()}">
          ${(() => {
            if (!d.is_active) return '● Vô hiệu';
            if (!d.last_seen) return '○ Chưa kết nối';
            const ago = (Date.now() - new Date(d.last_seen).getTime()) / 1000;
            if (ago < 60) return '● Hoạt động';
            const mins = Math.floor(ago / 60);
            if (mins < 60) return '○ Offline ' + mins + 'p trước';
            return '○ Offline ' + Math.floor(mins/60) + 'h trước';
          })()}
        </span>
      </td>
      <td>${new Date(d.created_at).toLocaleDateString('vi-VN')}</td>
      <td>
        <button class="btn btn-small ${d.is_active ? 'btn-secondary' : 'btn-success'}" 
                onclick="toggleDevice('${d.id}', ${!d.is_active})">
          ${d.is_active ? 'Tắt' : 'Bật'}
        </button>
        <button class="btn btn-small btn-danger" onclick="deleteDevice('${d.id}')">Xóa</button>
      </td>
    </tr>
  `).join('');
}

function showAddDevice() {
  document.getElementById('addDeviceForm').classList.remove('hidden');
}

function hideAddDevice() {
  document.getElementById('addDeviceForm').classList.add('hidden');
  document.getElementById('deviceName').value = '';
  document.getElementById('deviceLocation').value = '';
}

async function addDevice() {
  const name = document.getElementById('deviceName').value.trim();
  const location = document.getElementById('deviceLocation').value.trim();

  if (!name) {
    alert('Vui lòng nhập tên thiết bị');
    return;
  }

  try {
    const res = await fetch(`${API_BASE}/api/devices`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ name, location })
    });

    const device = await res.json();

    // Hiện modal với token
    document.getElementById('tokenValue').textContent = device.token;
    document.getElementById('tokenModal').classList.remove('hidden');

    hideAddDevice();
    loadDevices();
  } catch (error) {
    console.error('Lỗi tạo thiết bị:', error);
    alert('Lỗi tạo thiết bị!');
  }
}

async function toggleDevice(id, isActive) {
  try {
    await fetch(`${API_BASE}/api/devices/${id}/toggle`, {
      method: 'PATCH',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ is_active: isActive })
    });
    loadDevices();
  } catch (error) {
    console.error('Lỗi:', error);
  }
}

async function deleteDevice(id) {
  if (!confirm('Bạn chắc chắn muốn xóa thiết bị này? Tất cả dữ liệu sẽ bị mất.')) return;

  try {
    await fetch(`${API_BASE}/api/devices/${id}`, { method: 'DELETE' });
    loadDevices();
  } catch (error) {
    console.error('Lỗi xóa thiết bị:', error);
  }
}

// ===== CẢNH BÁO =====
async function loadAlerts() {
  try {
    const res = await fetch(`${API_BASE}/api/alerts?limit=50`);
    const alerts = await res.json();
    renderAlerts(alerts);
  } catch (error) {
    console.error('Lỗi tải cảnh báo:', error);
  }
}

function renderAlerts(alerts) {
  const tbody = document.getElementById('alertsBody');

  if (!alerts || alerts.length === 0) {
    tbody.innerHTML = '<tr><td colspan="7" class="empty-state">Chưa có cảnh báo nào. Hệ thống đang hoạt động bình thường! ✅</td></tr>';
    return;
  }

  unacknowledgedAlerts = alerts.filter(a => !a.acknowledged).length;
  document.getElementById('alertBadge').textContent = unacknowledgedAlerts;

  tbody.innerHTML = '';
  alerts.forEach(a => {
    tbody.appendChild(createAlertRow(a));
  });
}

function createAlertRow(alert) {
  const row = document.createElement('tr');
  row.innerHTML = `
    <td>${new Date(alert.created_at).toLocaleString('vi-VN')}</td>
    <td>${escapeHtml(alert.devices?.name || 'N/A')}</td>
    <td>${escapeHtml(alert.devices?.location || 'N/A')}</td>
    <td><strong style="color: var(--accent-red)">${alert.smoke_level}</strong></td>
    <td>${alert.temperature != null ? alert.temperature.toFixed(1) + '°C' : 'N/A'}</td>
    <td>
      <span class="status-badge ${alert.acknowledged ? 'acknowledged' : 'unacknowledged'}">
        ${alert.acknowledged ? '✓ Đã xác nhận' : '⚠ Chưa xác nhận'}
      </span>
    </td>
    <td>
      ${!alert.acknowledged ? `<button class="btn btn-small btn-success" onclick="acknowledgeAlert('${alert.id}')">Xác nhận</button>` : ''}
    </td>
  `;
  return row;
}

async function acknowledgeAlert(id) {
  try {
    await fetch(`${API_BASE}/api/alerts/${id}/acknowledge`, { method: 'PATCH' });
    loadAlerts();
  } catch (error) {
    console.error('Lỗi:', error);
  }
}

// ===== TOKEN MODAL =====
function closeTokenModal() {
  document.getElementById('tokenModal').classList.add('hidden');
}

function copyToken() {
  const token = document.getElementById('tokenValue').textContent;
  copyToClipboard(token);
}

// ===== TABS =====
function switchTab(tabName) {
  // Cập nhật nút tab
  document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
  document.querySelector(`[data-tab="${tabName}"]`).classList.add('active');

  // Cập nhật nội dung
  document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
  document.getElementById(`tab-${tabName}`).classList.add('active');

  // Tải lại dữ liệu khi chuyển tab
  if (tabName === 'devices') loadDevices();
  if (tabName === 'alerts') loadAlerts();
}

// ===== TIỆN ÍCH =====
function escapeHtml(text) {
  if (!text) return '';
  const div = document.createElement('div');
  div.textContent = text;
  return div.innerHTML;
}

function copyToClipboard(text) {
  navigator.clipboard.writeText(text).then(() => {
    // Hiệu ứng nhỏ khi sao chép
    const toast = document.createElement('div');
    toast.textContent = '✅ Đã sao chép!';
    toast.style.cssText = `
      position: fixed; bottom: 24px; right: 24px; 
      background: #10b981; color: white; 
      padding: 10px 20px; border-radius: 8px; 
      font-size: 14px; font-weight: 600; z-index: 1000;
      animation: fadeIn 0.3s ease;
    `;
    document.body.appendChild(toast);
    setTimeout(() => toast.remove(), 2000);
  }).catch(() => {
    alert('Không thể sao chép. Vui lòng sao chép thủ công.');
  });
}
