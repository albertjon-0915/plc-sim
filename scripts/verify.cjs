const fs = require('fs');
let h = fs.readFileSync('index.html', 'utf8');
const refs = [...h.matchAll(/(?:src|href)="([^"]+)"/gi)]
  .filter(m => m[1] && (m[1].startsWith('_files') || m[1].startsWith('./_files')));
console.log('Asset references:');
refs.forEach(r => console.log('  ' + r[1]));

// Also check for remaining long filename refs
const badRefs = h.match(/PickettPLC[^\/]*?_files/gi);
if (badRefs) {
  console.log('\n⚠️ Still has long-filename refs:', badRefs.length);
} else {
  console.log('\n✅ No long-filename references remaining');
}
