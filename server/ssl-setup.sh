#!/bin/bash
# Script cài SSL tự động cho tranhungdaocfs.site
# Chạy một lần trên Ubuntu server
# Cách dùng: chmod +x ssl-setup.sh && sudo ./ssl-setup.sh

set -e

DOMAIN="tranhungdaocfs.site"
EMAIL="your@email.com"  # <-- Đổi thành email thật

echo "======================================"
echo " Cài SSL cho $DOMAIN"
echo "======================================"

# Bước 1: Dùng nginx-init.conf (HTTP only) để certbot xác thực
echo "[1/4] Chuyển sang nginx HTTP-only..."
cp nginx.conf nginx.conf.backup
cp nginx-init.conf nginx.conf
docker compose down
docker compose up -d

# Đợi nginx khởi động
sleep 5

# Bước 2: Tạo thư mục certbot và lấy cert
echo "[2/4] Lấy SSL certificate từ Let's Encrypt..."
mkdir -p certbot/conf certbot/www

docker run --rm \
  -v "$(pwd)/certbot/conf:/etc/letsencrypt" \
  -v "$(pwd)/certbot/www:/var/www/certbot" \
  certbot/certbot certonly \
  --webroot \
  -w /var/www/certbot \
  --email "$EMAIL" \
  -d "$DOMAIN" \
  --agree-tos \
  --no-eff-email

# Bước 3: Khôi phục nginx.conf đầy đủ (có HTTPS)
echo "[3/4] Bật HTTPS trong nginx..."
cp nginx.conf.backup nginx.conf

# Bước 4: Restart với SSL
echo "[4/4] Khởi động lại với SSL..."
docker compose down
docker compose up -d

echo ""
echo "======================================"
echo " DONE! Dashboard: https://$DOMAIN"
echo "======================================"
