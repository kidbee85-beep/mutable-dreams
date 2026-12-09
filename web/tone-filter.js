/* Local catalogue filtering only: no instrument, MIDI, storage or audio access. */
const DreamsToneFilter=Object.freeze({
 choose(catalog,names,query='',limit=catalog.length,current=-1){
  const count=Number.isInteger(limit)&&limit>=0?Math.min(limit,catalog.length):catalog.length;
  const available=catalog.slice(0,count),words=String(query).slice(0,80).toLowerCase().trim().split(/\s+/).filter(Boolean);
  const matches=available.filter(t=>{const text=(t.name+' '+(names[t.model]||'')).toLowerCase();return words.every(w=>text.includes(w));});
  return {matches,total:available.length,current:matches.some(t=>t.id===current)?null:available.find(t=>t.id===current)||null};
 }
});
