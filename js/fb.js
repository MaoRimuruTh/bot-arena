import { firebaseConfig, FB_VERSION } from "./config.js?v=20261225140657";
const base = `https://www.gstatic.com/firebasejs/${FB_VERSION}/`;
const { initializeApp } = await import(base + "firebase-app.js");
const A = await import(base + "firebase-auth.js");
const F = await import(base + "firebase-firestore.js");

export const app = initializeApp(firebaseConfig);
export const auth = A.getAuth(app);
// Long polling always: on some networks (office or school proxies) the streaming connection breaks ("Listen stream
// transport errored") and reads then came back as if documents did not exist (Rimuru's mat, sleeve, figure and
// settings "gone"), while the data was safe on the server. Auto-detection did not catch it; long polling works everywhere.
export const db = F.initializeFirestore(app, { localCache: F.persistentLocalCache({ tabManager: F.persistentMultipleTabManager() }), experimentalForceLongPolling: true });
export { F };

export async function signIn() {
  const p = new A.GoogleAuthProvider(); p.setCustomParameters({ prompt: "select_account" });
  try { await A.signInWithPopup(auth, p); }
  catch (e) {
    if (e && (e.code === "auth/popup-blocked" || e.code === "auth/operation-not-supported-in-this-environment")) return A.signInWithRedirect(auth, p);
    throw e;
  }
}
export const signOut = () => A.signOut(auth);
export const onUser = (cb) => A.onAuthStateChanged(auth, cb);

export const Me = { user: null, profile: null, uid: null };
export async function ensureProfile(user) {
  const ref = F.doc(db, "users", user.uid);
  // a read that fails (offline, a slow start, another tab holding the local cache) is not "no profile": try the server
  // again, and if it still fails say so, rather than trying to create a profile over the existing one (which the rules
  // refuse with "Missing or insufficient permissions")
  let snap = null, err = null;
  for (let k = 0; k < 3 && !snap; k++) { try { snap = await (k ? F.getDocFromServer(ref) : F.getDoc(ref)); } catch (e) { err = e; await new Promise((r) => setTimeout(r, 800 * (k + 1))); } }
  if (!snap) { const e = new Error("อ่านข้อมูลบัญชีไม่ได้ (" + ((err && (err.code || err.message)) || "?") + ") ลองใหม่อีกครั้ง"); e.retry = true; throw e; }
  // "no profile" from this device's copy of the database may be stale: only the server can say an account is new
  if (!snap.exists() || (snap.metadata && snap.metadata.fromCache)) {
    try { snap = await F.getDocFromServer(ref); }
    catch (e) { if (!snap.exists()) { const er = new Error("อ่านข้อมูลบัญชีจากเซิร์ฟเวอร์ไม่ได้ (" + (e.code || e.message) + ") ลองใหม่อีกครั้ง"); er.retry = true; throw er; } }
  }
  if (!snap.exists()) {
    const baseDoc = { name: user.displayName || "ผู้เล่น", email: user.email || "", photo: user.photoURL || "", createdAt: Date.now(), lastSeen: Date.now() };
    // the very first account becomes the owner (rules allow it only while meta/owner does not exist)
    try { const b = F.writeBatch(db); b.set(ref, { ...baseDoc, status: "approved", role: "owner" }); b.set(F.doc(db, "meta", "owner"), { uid: user.uid, at: Date.now() }); await b.commit(); }
    catch { try { await F.setDoc(ref, { ...baseDoc, status: "pending", role: "member" }); } catch (e) { throw new Error("สร้างบัญชีใหม่ไม่ได้ (" + (e.code || e.message) + ")"); } }
    snap = await F.getDocFromServer(ref);
  } else {
    F.updateDoc(ref, { lastSeen: Date.now(), name: user.displayName || snap.data().name, photo: user.photoURL || "" }).catch(() => {});
  }
  Me.user = user; Me.uid = user.uid; Me.profile = snap.data();
  return Me.profile;
}
export const myName = () => (Me.profile && (Me.profile.nick || Me.profile.name)) || "ผู้เล่น";
export const myAvatar = () => (Me.profile && (Me.profile.avatar || Me.profile.photo)) || "";
export const saveProfile = (patch) => F.updateDoc(F.doc(db, "users", Me.uid), patch);
export const watchMe = (cb) => F.onSnapshot(F.doc(db, "users", Me.uid), (s) => { Me.profile = s.data(); cb(Me.profile); }, () => {});

// ---------- live data ----------
export const Data = { decks: [], matches: [], owned: {}, skins: {}, favs: {}, prices: {}, users: [], meta: {}, ready: { decks: false, matches: false }, listeners: new Set() };
const emit = () => Data.listeners.forEach((f) => { try { f(); } catch (e) { console.error(e); } });
const unsubs = [];
// friends' decks are shared: one that is not shaped like a deck must not take the pages down for everybody
const isMap = (x) => !!x && typeof x === "object" && !Array.isArray(x);
const okDeck = (d) => isMap(d.main) && (d.life == null || Array.isArray(d.life)) && (d.ace == null || Array.isArray(d.ace)) && Object.values(d.main).every((n) => Number.isFinite(+n) && +n >= 0 && +n <= 50);
const tidyDeck = (d) => ({ ...d, name: String(d.name || "เด็คไม่มีชื่อ").slice(0, 80), ownerName: String(d.ownerName || "").slice(0, 60), plan: typeof d.plan === "string" ? d.plan : "", notes: typeof d.notes === "string" ? d.notes : "", updatedAt: +d.updatedAt || 0 });
export function startData() {
  unsubs.forEach((u) => u()); unsubs.length = 0;
  unsubs.push(F.onSnapshot(F.collection(db, "decks"), (s) => { Data.decks = s.docs.map((d) => ({ id: d.id, ...d.data() })).filter(okDeck).map(tidyDeck).sort((a, b) => (b.updatedAt || 0) - (a.updatedAt || 0)); Data.ready.decks = true; emit(); }, (e) => { console.warn(e); Data.ready.decks = true; emit(); }));
  unsubs.push(F.onSnapshot(F.query(F.collection(db, "matches"), F.where("uid", "==", Me.uid)), (s) => { Data.matches = s.docs.map((d) => ({ id: d.id, ...d.data() })).sort((a, b) => (b.at || 0) - (a.at || 0)); Data.ready.matches = true; emit(); }, (e) => { console.warn(e); Data.ready.matches = true; emit(); }));
  unsubs.push(F.onSnapshot(F.doc(db, "users", Me.uid, "private", "owned"), (s) => { Data.owned = (s.exists() && s.data().cards) || {}; emit(); }, () => {}));
  unsubs.push(F.onSnapshot(F.doc(db, "users", Me.uid, "private", "skins"), (s) => { Data.skinDoc = s.exists() ? s.data() : null; Data.refreshSkins(); emit(); }, () => {}));
  unsubs.push(F.onSnapshot(F.doc(db, "users", Me.uid, "private", "favs"), (s) => { Data.favs = (s.exists() && s.data().cards) || {}; emit(); }, () => {}));
  unsubs.push(F.onSnapshot(F.doc(db, "users", Me.uid, "private", "prices"), (s) => { Data.prices = (s.exists() && s.data().cards) || {}; emit(); }, () => {}));
  unsubs.push(F.onSnapshot(F.doc(db, "meta", "config"), (s) => { Data.meta = (s.exists() && s.data()) || {}; emit(); }, () => {}));
  // Ciel's theme decks are the owner's own: kept in the owner's private data (null = not there yet, see cielDecks)
  if (Me.profile && Me.profile.role === "owner") unsubs.push(F.onSnapshot(F.doc(db, "users", Me.uid, "private", "ciel"), (s) => { let list = null; try { list = s.exists() ? JSON.parse(s.data().json || "[]") : null; } catch { list = []; } Data.ciel = list; Data.cielRev = s.exists() ? +(s.data().rev || 1) : 0; Data.cielSeen = true; emit(); }, () => { Data.cielSeen = true; emit(); }));
  if (Me.profile && Me.profile.role === "owner") unsubs.push(F.onSnapshot(F.collection(db, "users"), (s) => { Data.users = s.docs.map((d) => ({ id: d.id, ...d.data() })); emit(); }, () => {}));
}
export async function saveDeck(deck) {
  const now = Date.now(); const id = deck.id || F.doc(F.collection(db, "decks")).id;
  const body = { name: deck.name || "เด็คไม่มีชื่อ", owner: Me.uid, ownerName: myName(), main: deck.main || {}, life: deck.life || [], ace: deck.ace || [], style: deck.style || "", plan: deck.plan || "", notes: deck.notes || "", updatedAt: now, createdAt: deck.createdAt || now };
  await F.setDoc(F.doc(db, "decks", id), body); return id;
}
export const deleteDeck = (id) => F.deleteDoc(F.doc(db, "decks", id));
let ownTimer = null;
export function saveOwned() { clearTimeout(ownTimer); ownTimer = setTimeout(() => F.setDoc(F.doc(db, "users", Me.uid, "private", "owned"), { cards: Data.owned, updatedAt: Date.now() }).catch((e) => console.warn(e)), 700); }
// Skins are saved by print code ("BT09-042-UR" → "BT09-042-SCR") so they survive updates to the official card
// data; in memory they stay a map of card index → card index. cards.js provides the codec once cards are loaded.
Data.skinDoc = null; Data.skinCodec = null;
Data.refreshSkins = () => {
  const doc = Data.skinDoc, codec = Data.skinCodec, ready = codec && codec.ready();
  if (!doc) { Data.skins = {}; return; }
  if (doc.prints) { if (ready) Data.skins = codec.decode(doc.prints); return; } // wait for the card data before decoding
  Data.skins = doc.cards || {}; // old format (card indexes): convert it once, while the indexes still match
  if (ready && Object.keys(Data.skins).length) saveSkins();
};
let skinTimer = null;
export function saveSkins() { clearTimeout(skinTimer); skinTimer = setTimeout(() => { const c = Data.skinCodec; const body = c && c.ready() ? { prints: c.encode(Data.skins), updatedAt: Date.now() } : { cards: Data.skins, updatedAt: Date.now() };
  F.setDoc(F.doc(db, "users", Me.uid, "private", "skins"), body).catch((e) => console.warn(e)); }, 500); }
let favTimer = null; // favourite cards, keyed by "print-rarity" so the list survives card-data updates
export function saveFavs() { clearTimeout(favTimer); favTimer = setTimeout(() => F.setDoc(F.doc(db, "users", Me.uid, "private", "favs"), { cards: Data.favs, updatedAt: Date.now() }).catch((e) => console.warn(e)), 400); }
// prices the player noted down from shops / marketplaces (reference only — nothing is bought or sold here)
export function savePrices() { return F.setDoc(F.doc(db, "users", Me.uid, "private", "prices"), { cards: Data.prices, updatedAt: Date.now() }).catch((e) => console.warn(e)); }
// questions to Ciel from inside the app (owner account only, see firestore.rules)
const inboxCol = () => F.collection(db, "users", Me.uid, "inbox");
export const addQuestion = ({ text, ctx }) => F.setDoc(F.doc(inboxCol()), { text: String(text).slice(0, 2000), ctx: ctx || {}, at: Date.now(), answer: "", answeredAt: 0 });
export const watchInbox = (cb) => F.onSnapshot(inboxCol(), (s) => cb(s.docs.map((d) => ({ id: d.id, ...d.data() })).sort((a, b) => (b.at || 0) - (a.at || 0))), () => cb([]));
export const answerQuestion = (id, answer) => F.updateDoc(F.doc(inboxCol(), id), { answer: String(answer).slice(0, 4000), answeredAt: Date.now() });
export const deleteQuestion = (id) => F.deleteDoc(F.doc(inboxCol(), id));
export const saveCiel = (list, rev = 1) => F.setDoc(F.doc(db, "users", Me.uid, "private", "ciel"), { json: JSON.stringify(list), rev, updatedAt: Date.now() });
export const saveMatch = (id, body) => F.setDoc(F.doc(db, "matches", id), body);
export const setUserStatus = (uid, status) => F.updateDoc(F.doc(db, "users", uid), { status });
export const setMeta = (patch) => F.setDoc(F.doc(db, "meta", "config"), patch, { merge: true });
// games (friends)
export const gameRef = (id) => F.doc(db, "games", id);
export const newGameId = () => F.doc(F.collection(db, "games")).id;
export const watchLobby = (cb) => F.onSnapshot(F.query(F.collection(db, "games"), F.where("status", "in", ["waiting", "seeding"])), (s) => cb(s.docs.map((d) => ({ id: d.id, ...d.data() }))), () => cb([]));
// finished games (any approved member may read them): the friends' ladder is worked out from these, read once when needed
export const finishedGames = () => F.getDocs(F.query(F.collection(db, "games"), F.where("status", "==", "over"))).then((s) => s.docs.map((d) => ({ id: d.id, ...d.data() })), () => []);
// a replay shared with the friends: one document (the set-up and every action as JSON), readable by approved members only
export const shareReplayDoc = (id, body) => F.setDoc(F.doc(db, "replays", id), body);
export const loadSharedReplay = (id) => F.getDoc(F.doc(db, "replays", id)).then((s) => (s.exists() ? s.data() : null));
// games being played right now, so friends can watch (hands stay hidden) or a player can get back into their own game
export const watchPlaying = (cb) => F.onSnapshot(F.query(F.collection(db, "games"), F.where("status", "==", "playing")), (s) => cb(s.docs.map((d) => ({ id: d.id, ...d.data() }))), () => cb([]));
