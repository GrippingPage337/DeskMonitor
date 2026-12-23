// Pipe the frame_test executable's output into node tools/bench/check_page.js.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync('firmware/DeskMonitor/phone_page.h','utf8');
const code=html.split('<script>')[1].split('</script>')[0];
new vm.Script(code);
const bytes=fs.readFileSync(0);
const document={getElementById(){},querySelector(){return {getContext(){return {
 createImageData:()=>({data:new Uint8ClampedArray(320*240*4)}),
 putImageData(image){
  for(let y=0;y<240;y++)for(let x=0;x<320;x++){
   let i=4*(320*y+x);
   assert.deepEqual(Array.from(image.data.slice(i,i+4)),[y,y%2?x%256:255,17,255]);
  }
 }
}}}}};
vm.runInNewContext(code.split('let pending=')[0]+'draw(bytes)',{document,bytes});
console.log('Phone decoder matched all 76,800 pixels');
