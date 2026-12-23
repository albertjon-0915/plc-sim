const fs = require('fs');
const path = require('path');

const projDir = __dirname + '/..';
let html = fs.readFileSync(path.join(projDir, 'index.html'), 'utf8');

// Strategy: find ANY reference that contains "_files" or matches the pattern
// PickettPLC * _ PICKETTECH_files and replace it with _files/assets
html = html.split('\n').map(line => {
  // Replace patterns like "./PickettPLC..._files/xxx" → "_files/assets/xxx"
  // Use a flexible regex for the variable filename prefix
  return line.replace(/(\.\/)?PickettPLC[^\/]*?_files(\/[^\s'"]*)/g, '_files/assets$2');
}).join('\n');

console.log(`After fix (${(html.length/1024).toFixed(1)} KB)`);

// Verify
const re = /PickettPLC.*?_files/gi;
const left = [...html.matchAll(re)];
if (left.length === 0) console.log('✅ All long-file references removed');
else console.log(`⚠️ ${left.length} remaining`);

// Check new refs
const srcRefs = [...html.matchAll(/(?:src|href)="([^"]+)"/gi)]
  .filter(m => m[1] && !m[1].startsWith('http') && !m[1].startsWith('#'));
console.log('Local file refs:', srcRefs.map(m=>m[1]));

// Write back
fs.writeFileSync(path.join(projDir, 'index.html'), html, 'utf8');
