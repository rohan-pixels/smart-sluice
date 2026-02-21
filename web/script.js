import { initializeApp } from
"https://www.gstatic.com/firebasejs/10.7.1/firebase-app.js";

import {
  getDatabase,
  ref,
  onValue,
  update,
  get
} from
"https://www.gstatic.com/firebasejs/10.7.1/firebase-database.js";

/* =========================
   FIREBASE CONFIG
========================= */

const firebaseConfig = {
  apiKey: "AIzaSyBBToRSf1El5qwKC6etBdPHpZDQWyVvGDY",
  databaseURL: "https://eyantra-pi-default-rtdb.asia-southeast1.firebasedatabase.app"
};

const app = initializeApp(firebaseConfig);
const db = getDatabase(app);

const basePath = "plots/plot_1/nodes/1";

const liveRef = ref(db, basePath + "/liveData");
const historyRef = ref(db, basePath + "/history");
const settingsRef = ref(db, basePath + "/settings");

/* =========================
   WAIT FOR DOM
========================= */

document.addEventListener("DOMContentLoaded", () => {

  const waterEl = document.getElementById("waterLevel");
  const gateEl = document.getElementById("gateStatus");
  const statusEl = document.getElementById("status");
  const targetInput = document.getElementById("targetInput");

  const updateBtn = document.getElementById("updateBtn");
  const openBtn = document.getElementById("openBtn");
  const closeBtn = document.getElementById("closeBtn");

  /* =========================
     CREATE CHART
  ========================= */

  const ctx = document.getElementById("chart").getContext("2d");

  const chart = new Chart(ctx, {
    type: "line",
    data: {
      labels: [],
      datasets: [{
        label: "Water Level (cm)",
        data: [],
        borderColor: "#00F5A0",
        backgroundColor: "rgba(0,245,160,0.15)",
        borderWidth: 3,
        tension: 0.4,
        fill: true,
        pointRadius: 3
      }]
    },
    options: {
      responsive: true,
      animation: false,
      scales: {
        x: { ticks: { color: "#aaa" } },
        y: { ticks: { color: "#aaa" } }
      }
    }
  });

  /* =========================
     LIVE DATA
  ========================= */

  onValue(liveRef, (snapshot) => {

    const data = snapshot.val();

    if (!data) {
      statusEl.innerText = "NO DATA";
      return;
    }

    statusEl.innerText = "LIVE";

    waterEl.innerText =
      Number(data.waterLevel).toFixed(2) + " cm";

    gateEl.innerText = data.gateStatus;
    gateEl.style.color =
      data.gateStatus === "OPEN"
        ? "#00F5A0"
        : "#FF3B30";
  });

  /* =========================
     HISTORY GRAPH (WORKING)
  ========================= */

  onValue(historyRef, (snapshot) => {

    const data = snapshot.val();

    if (!data) {
      chart.data.labels = [];
      chart.data.datasets[0].data = [];
      chart.update();
      return;
    }

    // Convert object to array safely
    const records = [];

    for (const key in data) {

      if (!data.hasOwnProperty(key)) continue;

      const level = data[key].waterLevel;

      if (level === undefined) continue;
      if (isNaN(Number(key))) continue;

      records.push({
        time: Number(key),           // seconds
        level: Number(level)
      });
    }

    // sort ascending
    records.sort((a, b) => a.time - b.time);

    // take last 20
    const last20 = records.slice(-20);

    // clear chart
    chart.data.labels = [];
    chart.data.datasets[0].data = [];

    last20.forEach(record => {

      const formattedTime =
        new Date(record.time * 1000).toLocaleTimeString();

      chart.data.labels.push(formattedTime);
      chart.data.datasets[0].data.push(record.level);
    });

    chart.update();
  });

  /* =========================
     BUTTON EVENTS
  ========================= */

  updateBtn.addEventListener("click", async () => {

    const target = parseFloat(targetInput.value);

    if (isNaN(target)) {
      alert("Enter valid number");
      return;
    }

    const snap = await get(settingsRef);
    const currentCommand = snap.val()?.commandId || 0;

    await update(settingsRef, {
      targetLevel: target,
      commandId: currentCommand + 1
    });

    alert("Target Updated");
  });

  openBtn.addEventListener("click", async () => {

    const snap = await get(settingsRef);
    const currentCommand = snap.val()?.commandId || 0;

    await update(settingsRef, {
      gateCommand: "OPEN",
      commandId: currentCommand + 1
    });

    alert("Gate Open Command Sent");
  });

  closeBtn.addEventListener("click", async () => {

    const snap = await get(settingsRef);
    const currentCommand = snap.val()?.commandId || 0;

    await update(settingsRef, {
      gateCommand: "CLOSE",
      commandId: currentCommand + 1
    });

    alert("Gate Close Command Sent");
  });

});