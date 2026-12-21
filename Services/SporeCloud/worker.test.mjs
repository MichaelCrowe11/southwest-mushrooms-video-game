import { test } from "node:test";
import assert from "node:assert/strict";
import { DatabaseSync } from "node:sqlite";
import { readFileSync } from "node:fs";
import { issueSession } from "./sessions.mjs";
import { handle } from "./worker.mjs";

const migration = readFileSync(new URL("./migrations/0001_cloud.sql",import.meta.url),"utf8");
const save = {stage:3,endings:1,refugeBits:2,whisperBits:3,regionBits:0,skillBits:0,storyBits:2147483647,needsDuel:true};
const opt = {avatar:"pip",cloudSync:true,revision:0};
async function fixture(t) {
  const sql = new DatabaseSync(":memory:");
  t.after(() => sql.close());
  sql.exec(migration);
  const db = {prepare(query) {
    const stmt = sql.prepare(query);
    return {bind(...args) { return {
      first: async () => stmt.get(...args) ?? null,
      all: async () => ({results:stmt.all(...args)}),
      run: async () => ({meta:stmt.run(...args)})
    }; }};
  }};
  const profile = crypto.randomUUID();
  const token = await issueSession(db,profile,100);
  async function request(path, method="GET", data, auth=token, now=100, type="application/json") {
    const headers = {"content-type":type};
    if (auth) headers.authorization = "Bearer " + auth;
    const res = await handle(new Request("https://test.invalid/v1/"+path,{
      method,headers,body:typeof data === "string" ? data : JSON.stringify(data)
    }),db,()=>now);
    assert.match(res.headers.get("cache-control"),/no-store/);
    return {status:res.status,body:await res.json()};
  }
  return {request,sql,db,token,profile};
}

test("bearer auth, expiry, default privacy and schema", async t => {
  const {request,sql,token} = await fixture(t);
  assert.notEqual(sql.prepare("SELECT digest FROM sessions").get().digest,token);
  for (const auth of [null,"invalid","0".repeat(64)])
    assert.equal((await request("profile","GET",undefined,auth)).status,401);
  assert.equal((await request("profile","GET",undefined,token,3700)).status,401);
  assert.deepEqual((await request("profile")).body,{avatar:"courier",cloudSync:false,revision:0});
  assert.equal((await request("save")).status,403);
  assert.equal((await request("save","PUT",{revision:0,save})).status,403);
  assert.deepEqual((await request("save/schema","GET",undefined,null)).body.required,Object.keys(save));
});

test("atomic revision check across devices, opt out, stale opt in, profile erasure", async t => {
  const {request,db,profile} = await fixture(t);
  const second = await issueSession(db,profile,100);
  const other = await issueSession(db,crypto.randomUUID(),100);
  assert.equal((await request("profile","PUT",opt)).status,200);
  assert.deepEqual((await request("save")).body,{revision:0,save:null});
  const writes = await Promise.all([undefined,second].map((auth,i)=>
    request("save","PUT",{revision:0,save:{...save,stage:i}},auth)));
  assert.deepEqual(writes.map(w=>w.status).sort(),[200,409]);
  assert.deepEqual((await request("save")).body,{revision:1,save:{...save,stage:writes.findIndex(w=>w.status===200)}});
  assert.equal((await request("save","GET",undefined,other)).status,403);
  assert.equal((await request("save","DELETE",{revision:0})).status,409);
  assert.deepEqual((await request("save","DELETE",{revision:1})).body,{revision:2,cloudSync:false});
  assert.equal((await request("profile","PUT",opt,second)).status,409);
  assert.equal((await request("save")).status,403);
  await request("profile","PUT",{...opt,revision:2});
  assert.deepEqual((await request("save")).body,{revision:2,save:null});
  assert.equal((await request("profile","DELETE")).status,200);
  assert.equal((await request("profile","GET",undefined,second)).status,401);
  assert.equal((await request("profile","GET",undefined,other)).status,200);
});

test("closed schema, integer ranges, size and media type", async t => {
  const {request} = await fixture(t);
  for (const bad of [null,{}, {...opt,avatar:"unlisted"}, {...opt,cloudSync:1}])
    assert.equal((await request("profile","PUT",bad)).status,422);
  await request("profile","PUT",opt);
  for (const patch of [{stage:-1},{endings:1.3},{skillBits:2147483648},{storyBits:"0"},{needsDuel:1},{regionBits:undefined},{purchases:[]}])
    assert.equal((await request("save","PUT",{revision:0,save:{...save,...patch}})).status,422);
  assert.equal((await request("save","PUT","{")).status,400);
  assert.equal((await request("save","PUT"," ".repeat(4097))).status,413);
  assert.equal((await request("save","PUT","{}",undefined,100,"text/plain")).status,415);
  assert.equal((await request("save")).body.revision,0);
});

test("events are active only within the half-open UTC window", async t => {
  const {request,sql} = await fixture(t);
  sql.exec("INSERT INTO live_events VALUES ('rain','First rain',100,110), ('mist','Morning mist',90,100)");
  assert.equal((await request("events","GET",undefined,null)).status,401);
  assert.deepEqual((await request("events")).body.events.map(e=>e.id),["rain"]);
  assert.deepEqual((await request("events","GET",undefined,undefined,110)).body.events,[]);
  assert.throws(()=>sql.exec("INSERT INTO live_events VALUES ('bad','Bad',110,110)"));
});
