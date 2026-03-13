const fs = require('fs');
const { execSync } = require('child_process');

const markedOutput = execSync('npx -y marked README.md', { cwd: 'd:\\DuAn\\gacha', encoding: 'utf-8' });

const html = `<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<style>
  body { font-family: 'Times New Roman', serif; font-size: 13pt; line-height: 1.8; margin: 40px; color: #222; }
  h1 { font-size: 18pt; text-align: center; color: #1a365d; margin-bottom: 5px; }
  h2 { font-size: 15pt; color: #2c5282; border-bottom: 2px solid #2c5282; padding-bottom: 5px; margin-top: 25px; }
  h3 { font-size: 13pt; color: #2d3748; margin-top: 15px; }
  blockquote { text-align: center; font-style: italic; color: #555; border: none; }
  strong { color: #1a365d; }
  hr { border: 1px solid #e2e8f0; margin: 20px 0; }
</style>
</head>
<body>
${markedOutput}
</body>
</html>`;

fs.writeFileSync('d:\\\\DuAn\\\\gacha\\\\thuyet_trinh_stem.html', html, 'utf-8');
console.log('Done!');
