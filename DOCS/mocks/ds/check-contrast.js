// Contrast check for the mock kit: every text, edge and button pair, both moods, both themes,
// every app colour, against WCAG 2.2 AA. Run: node mocks/ds/check-contrast.js (prints failures).
const fs=require('fs'); const M=__dirname+'/';
global.window={}; global.location={search:''}; global.document={addEventListener(){},querySelector(){return null},querySelectorAll(){return []}}; eval(fs.readFileSync(M+'ds.js','utf8')); const {deriveAccent,contrast,BRANDS}=window.ds;
const css=fs.readFileSync(M+'ds.css','utf8');
const block=sel=>{const i=css.indexOf(sel+' {'); const j=css.indexOf('}',i); const o={}; for(const m of css.slice(i,j).matchAll(/--([a-z-]+):\s*(#[0-9A-Fa-f]{6})/g)) o[m[1]]=m[2].toUpperCase(); return o;};
const base=block('.ds'), dark=block('.ds[data-theme=dark]'), stL=block('.ds[data-mood=stage]'), stD=block('.ds[data-mood=stage][data-theme=dark]');
const T={refined:{light:{...base},dark:{...base,...dark}}, stage:{light:{...base,...stL},dark:{...base,...dark,...stD}}};
let fails=[], count=0;
const chk=(ctx,fg,bg,a,b,need)=>{ if(!a||!b) return; const c=contrast(a,b); count++; if(c<need) fails.push(`${ctx}: ${fg} ${a} on ${bg} ${b} = ${c.toFixed(2)} (needs ${need})`); };
for(const mood of ['refined','stage']) for(const th of ['light','dark']) for(const [bk,b] of Object.entries(BRANDS)){
 const t={...T[mood][th]}; const a=deriveAccent(b[1],th,mood==='stage'?'always':false,b[2]);
 if(b[3]){t.danger=b[3][th][0]; t['danger-soft']=b[3][th][1];}
 const ctx=`${mood}/${th}/${bk}`; const surf=['bg','panel','elevated','input','bar','sheet-side'];
 for(const s of surf){ for(const f of ['text','muted','faint']) chk(ctx,f,s,t[f],t[s],4.5); }
 for(const s of ['panel','bg']){ chk(ctx,'accent(link)',s,a.accent,t[s],4.5); for(const f of ['success','warning','danger','info']) chk(ctx,f,s,t[f],t[s],4.5); }
 chk(ctx,'accent','accent-soft',a.accent,a.soft,4.5);
 // a side list in a sheet: the hover tint and the selected row sit on sheet-side
 const hoverSide=window.ds.mix(t['sheet-side'],t.text,th==='dark'?.07:.06); for(const f of ['text','muted']) chk(ctx,f,'hover on sheet-side',t[f],hoverSide,4.5); chk(ctx,'text','accent-soft(selected row)',t.text,a.soft,4.5);
 chk(ctx,'button text','accent-strong',a.on,a.strong,4.5); chk(ctx,'button text','accent-hover',a.on,a.hover,4.5);
 if(mood==='refined') for(const f of ['success','warning','danger','info']) chk(ctx,f,f+'-soft(badge)',t[f],t[f+'-soft'],4.5);
 for(const s of ['panel','input']) chk(ctx,'outline(field edge)',s,t.outline,t[s],3);
 for(const s of ['panel','bg']) chk(ctx,'focus ring',s,t.focus,t[s],3);
 chk(ctx,'switch off (outline)','panel',t.outline,t.panel,3);
 // hairlines are decoration, but one nobody can see is a line missing: on the page, and on what floats
 for(const s of ['panel','bg']) chk(ctx,'border(hairline)',s,t.border,t[s],1.15);
 chk(ctx,'border-raised(hairline)','elevated',t['border-raised'],t.elevated,1.25);
 chk(ctx,'button text','accent-pressed',a.on,a.pressed,4.5);
 const mx=window.ds.mix, fa=th==='dark'?.09:.07;
 const noteBg={'note(fill on panel)':mx(t.panel,t.text,fa),'note(fill on elevated)':mx(t.elevated,t.text,fa),'warning note':t['warning-soft'],'error note':t['danger-soft'],'good-news note':t['success-soft']};
 // a note's bold lead and words on every note's colour. A note's way on is its button: links on a note's
 // tint fall to about 4:1 for some app colours (04-components, Status line and note box), so they are not offered
 if(mood==='refined') for(const [n,bgc] of Object.entries(noteBg)) chk(ctx,'text',n,t.text,bgc,4.5);
 // a paragraph's link in the link colour beside muted words, on the sheet and the page
 for(const s2 of ['elevated','panel']) chk(ctx,'link in a paragraph',s2,a.accent,t[s2],4.5);
 // the drop target: the box over a 90% wash of the page
 const takes=mx(t.bg,a.soft,.75), cannot=mx(t.bg,t.text,fa);
 for(const [n,bgc] of [['drop box',takes],['drop box, cannot take',cannot]]){ chk(ctx,'text',n,t.text,bgc,4.5); chk(ctx,'muted',n,t.muted,bgc,4.5); }
 chk(ctx,'drop icon (accent)','drop box',a.accent,takes,3); // the dashed edge is decoration: the words say what happens
}
const uniq=[...new Set(fails.map(f=>f.replace(/^[^:]+: /,'')))];
console.log(`pairs checked: ${count}, failing: ${fails.length}`);
const by={}; for(const f of fails){const [ctx,rest]=f.split(': '); const k=ctx.split('/').slice(0,2).join('/')+' | '+rest.replace(/ = .*/,'').replace(/#[0-9A-F]{6}/g,'').trim(); (by[k]=by[k]||[]).push(ctx.split('/')[2]+' '+rest.match(/= ([\d.]+)/)[1]);}
for(const [k,v] of Object.entries(by)) console.log(k,'->',v.join(', '));
