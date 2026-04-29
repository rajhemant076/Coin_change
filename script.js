/**
 * =============================================================================
 * script.js  —  Coin Change Problem Solver Frontend Logic
 * =============================================================================
 * Features:
 *   • Input validation with real-time feedback
 *   • Mode selection (Min Coins / Total Ways / Both)
 *   • API call to Flask backend (/api/solve)
 *   • DP table visualization (scrollable, highlighted cells)
 *   • Chosen coins + Greedy vs DP comparison
 *   • Dark / Light theme toggle with localStorage persistence
 *   • Export results as PDF (html2pdf.js)
 *   • Toast notifications
 *   • Loading states on buttons
 * =============================================================================
 */

"use strict";

/* ── API Configuration ───────────────────────────────────────────────────── */
const API_BASE = "";  // relative URL — works on localhost AND on Render/any deployment

/* ── DOM References ──────────────────────────────────────────────────────── */
const $ = (sel) => document.querySelector(sel);
const $$ = (sel) => [...document.querySelectorAll(sel)];

// Inputs
const inputNumCoins   = $("#numCoins");
const inputCoinValues = $("#coinValues");
const inputAmount     = $("#amount");
const coinTagsEl      = $("#coinTags");

// Errors
const errNumCoins   = $("#errNumCoins");
const errCoinValues = $("#errCoinValues");
const errAmount     = $("#errAmount");

// Buttons
const btnSolveMin   = $("#btnSolveMin");
const btnSolveWays  = $("#btnSolveWays");
const btnSolveAll   = $("#btnSolveAll");
const btnReset      = $("#btnReset");
const btnTheme      = $("#themeToggle");
const btnExport     = $("#exportBtn");

// Mode
const modeBtns = $$(".mode-btn");

// Results
const resultsPanel  = $("#resultsPanel");
const placeholder   = $("#placeholder");
const resultsInner  = $("#resultsInner");

// Stat cells
const statMinCoins  = $("#statMinCoins");
const statWays      = $("#statWays");
const statTime      = $("#statTime");
const statExecTime  = $("#statExecTime");

// Chosen coins
const chosenCoinsList = $("#chosenCoinsList");

// Greedy compare
const compareSection  = $("#compareSection");
const dpMinVal        = $("#dpMinVal");
const greedyMinVal    = $("#greedyMinVal");
const compareNote     = $("#compareNote");

// DP Tables
const dpMinSection    = $("#dpMinSection");
const dpWaysSection   = $("#dpWaysSection");
const dpMinTableBody  = $("#dpMinTableBody");
const dpMinTableHead  = $("#dpMinTableHead");
const dpWaysTableBody = $("#dpWaysTableBody");
const dpWaysTableHead = $("#dpWaysTableHead");

// Tabs
const tabBtns         = $$(".tab");

// Time bar
const timeBar         = $("#timeBar");

// Toast
const toastEl         = $("#toast");
let toastTimer        = null;

/* ── State ───────────────────────────────────────────────────────────────── */
let currentMode   = "both";    // "min" | "ways" | "both"
let lastResult    = null;      // Cache last API response

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  THEME                                                                      */
/* ═══════════════════════════════════════════════════════════════════════════ */

function initTheme() {
  const saved = localStorage.getItem("cc-theme") || "dark";
  if (saved === "light") document.body.classList.add("light-mode");
  updateThemeBtn();
}

function toggleTheme() {
  document.body.classList.toggle("light-mode");
  const isLight = document.body.classList.contains("light-mode");
  localStorage.setItem("cc-theme", isLight ? "light" : "dark");
  updateThemeBtn();
}

function updateThemeBtn() {
  const isLight = document.body.classList.contains("light-mode");
  btnTheme.innerHTML = isLight
    ? `<span>🌙</span> Dark`
    : `<span>☀️</span> Light`;
}

btnTheme?.addEventListener("click", toggleTheme);

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  COIN TAG BUILDER                                                           */
/* ═══════════════════════════════════════════════════════════════════════════ */

function renderCoinTags(coinStr) {
  if (!coinTagsEl) return;
  coinTagsEl.innerHTML = "";
  const parts = coinStr.split(",").map(s => parseInt(s.trim())).filter(n => !isNaN(n) && n > 0);
  parts.forEach((n, i) => {
    const tag = document.createElement("span");
    tag.className = "coin-tag";
    tag.textContent = n;
    tag.style.animationDelay = `${i * 40}ms`;
    coinTagsEl.appendChild(tag);
  });
}

inputCoinValues?.addEventListener("input", () => renderCoinTags(inputCoinValues.value));

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  MODE SELECTOR                                                              */
/* ═══════════════════════════════════════════════════════════════════════════ */

modeBtns.forEach(btn => {
  btn.addEventListener("click", () => {
    modeBtns.forEach(b => b.classList.remove("active"));
    btn.classList.add("active");
    currentMode = btn.dataset.mode;
  });
});

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  VALIDATION                                                                 */
/* ═══════════════════════════════════════════════════════════════════════════ */

function showErr(el, msg) {
  el.textContent = msg;
  el.classList.add("visible");
}
function clearErr(el) { el.classList.remove("visible"); }

function validate() {
  let ok = true;

  const nRaw = inputNumCoins?.value.trim();
  const n = parseInt(nRaw);
  if (!nRaw || isNaN(n) || n < 1 || n > 200) {
    showErr(errNumCoins, "Enter a number between 1 and 200.");
    inputNumCoins?.classList.add("error");
    ok = false;
  } else {
    clearErr(errNumCoins);
    inputNumCoins?.classList.remove("error");
  }

  const coinsRaw = inputCoinValues?.value.trim();
  if (!coinsRaw) {
    showErr(errCoinValues, "Enter coin denominations.");
    inputCoinValues?.classList.add("error");
    ok = false;
  } else {
    const coins = coinsRaw.split(",").map(s => parseInt(s.trim()));
    if (coins.some(c => isNaN(c) || c <= 0)) {
      showErr(errCoinValues, "All values must be positive integers.");
      inputCoinValues?.classList.add("error");
      ok = false;
    } else if (coins.length !== n) {
      showErr(errCoinValues, `Expected ${n} coin(s), got ${coins.length}.`);
      inputCoinValues?.classList.add("error");
      ok = false;
    } else {
      clearErr(errCoinValues);
      inputCoinValues?.classList.remove("error");
    }
  }

  const amtRaw = inputAmount?.value.trim();
  const amt = parseInt(amtRaw);
  if (!amtRaw || isNaN(amt) || amt < 0 || amt > 100000) {
    showErr(errAmount, "Enter an amount between 0 and 100,000.");
    inputAmount?.classList.add("error");
    ok = false;
  } else {
    clearErr(errAmount);
    inputAmount?.classList.remove("error");
  }

  return ok;
}

function parseInputs() {
  const coins = inputCoinValues.value.split(",").map(s => parseInt(s.trim()));
  const amount = parseInt(inputAmount.value.trim());
  return { coins, amount };
}

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  TABS                                                                       */
/* ═══════════════════════════════════════════════════════════════════════════ */

tabBtns.forEach(tab => {
  tab.addEventListener("click", () => {
    tabBtns.forEach(t => t.classList.remove("active"));
    tab.classList.add("active");
    $$(".tab-content").forEach(tc => tc.classList.remove("active"));
    const target = $("#" + tab.dataset.tab);
    if (target) target.classList.add("active");
  });
});

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  DP TABLE RENDERER                                                          */
/* ═══════════════════════════════════════════════════════════════════════════ */

/**
 * Build an HTML table from a flat DP array.
 * Shows index (amount) in the header and dp[i] in cells.
 * Highlights the target amount column.
 * Caps display at 201 cells to avoid DOM bloat.
 *
 * @param {number[]|string[]} dpArr   - DP table values
 * @param {number}            amount  - target amount (highlighted col)
 * @param {HTMLElement}       head    - thead element
 * @param {HTMLElement}       body    - tbody element
 * @param {string}            type    - "min" or "ways"
 */
function renderDPTable(dpArr, amount, head, body, type) {
  if (!head || !body || !dpArr || dpArr.length === 0) return;

  const MAX_SHOW = 201;
  const len = Math.min(dpArr.length, MAX_SHOW);
  const truncated = dpArr.length > MAX_SHOW;

  // Header row: indices
  let headHtml = "<tr><th>Amt→</th>";
  for (let i = 0; i < len; i++) {
    headHtml += `<th${i === amount ? ' style="color:#6c63ff"' : ""}>${i}</th>`;
  }
  if (truncated) headHtml += `<th>…</th>`;
  headHtml += "</tr>";
  head.innerHTML = headHtml;

  // Body row: dp values
  const label = type === "min" ? "dp[]" : "ways[]";
  let bodyHtml = `<tr><td style="font-weight:700;color:var(--text-secondary)">${label}</td>`;
  for (let i = 0; i < len; i++) {
    const val = dpArr[i];
    const isTarget = i === amount;
    const isInf = val === -1 || val === null;
    const display = isInf ? "∞" : val;
    let cls = "";
    if (isTarget) cls = "highlight";
    else if (isInf) cls = "inf-cell";
    bodyHtml += `<td class="${cls}">${display}</td>`;
  }
  if (truncated) bodyHtml += `<td style="color:var(--text-muted)">…</td>`;
  bodyHtml += "</tr>";
  body.innerHTML = bodyHtml;
}

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  RESULTS RENDERER                                                           */
/* ═══════════════════════════════════════════════════════════════════════════ */

function showResults(data) {
  lastResult = data;

  // Switch from placeholder to results view
  placeholder?.classList.add("hidden");
  resultsInner?.classList.remove("hidden");

  // ── Stats ────────────────────────────────────────────────────────────────
  if (data.minCoins !== undefined) {
    animateCount(statMinCoins, data.minCoins < 0 ? "∞" : data.minCoins);
  }
  if (data.totalWays !== undefined) {
    animateCount(statWays, data.totalWays);
  }

  const execTime = (data.timeMs ?? data.serverTimeMs ?? 0).toFixed(3);
  if (statTime) statTime.textContent = execTime + " ms";
  if (statExecTime) statExecTime.textContent = execTime + " ms";

  // Time bar animation
  if (timeBar) {
    const pct = Math.min((parseFloat(execTime) / 50) * 100, 100);
    setTimeout(() => { timeBar.style.width = pct + "%"; }, 100);
  }

  // ── Chosen Coins ─────────────────────────────────────────────────────────
  if (chosenCoinsList && data.chosenCoins) {
    chosenCoinsList.innerHTML = "";
    if (data.chosenCoins.length === 0) {
      chosenCoinsList.innerHTML = `<span style="color:var(--text-muted);font-size:.85rem">${
        data.minCoins === 0 ? "No coins needed (amount = 0)" : "No solution exists"
      }</span>`;
    } else {
      data.chosenCoins.forEach((c, i) => {
        const chip = document.createElement("span");
        chip.className = "coin-chip";
        chip.textContent = c;
        chip.style.animationDelay = `${i * 60}ms`;
        chosenCoinsList.appendChild(chip);
      });
    }
  }

  // ── Greedy Comparison ────────────────────────────────────────────────────
  if (compareSection && data.greedyCoins !== undefined && data.minCoins !== undefined) {
    compareSection.classList.remove("hidden");
    if (dpMinVal) dpMinVal.textContent = data.minCoins < 0 ? "∞" : data.minCoins;
    if (greedyMinVal) greedyMinVal.textContent = data.greedyCoins < 0 ? "∞" : data.greedyCoins;

    if (compareNote) {
      if (data.minCoins < 0 && data.greedyCoins < 0) {
        compareNote.textContent = "Both fail — impossible case.";
      } else if (data.greedyCoins < 0) {
        compareNote.textContent = "Greedy fails; DP finds a solution! DP wins.";
        compareNote.style.color = "var(--accent-4)";
      } else if (data.minCoins === data.greedyCoins) {
        compareNote.textContent = "Both agree! Greedy is optimal here.";
        compareNote.style.color = "var(--accent-4)";
      } else {
        compareNote.textContent = `DP saves ${data.greedyCoins - data.minCoins} coin(s) vs Greedy!`;
        compareNote.style.color = "var(--accent-1)";
      }
    }
  } else {
    compareSection?.classList.add("hidden");
  }

  // ── DP Tables ────────────────────────────────────────────────────────────
  const dpMinTbl  = data.dpMinTable ?? data.dpTable ?? null;
  const dpWaysTbl = data.dpWaysTable ?? data.dpTable ?? null;

  if (dpMinSection) {
    if (dpMinTbl && data.minCoins !== undefined) {
      dpMinSection.classList.remove("hidden");
      renderDPTable(dpMinTbl, data.amount, dpMinTableHead, dpMinTableBody, "min");
    } else {
      dpMinSection.classList.add("hidden");
    }
  }

  if (dpWaysSection) {
    if (dpWaysTbl && data.totalWays !== undefined) {
      dpWaysSection.classList.remove("hidden");
      renderDPTable(dpWaysTbl, data.amount, dpWaysTableHead, dpWaysTableBody, "ways");
    } else {
      dpWaysSection.classList.add("hidden");
    }
  }
}

/* ── Animated number counter ─────────────────────────────────────────────── */
function animateCount(el, target) {
  if (!el) return;
  const isNum = !isNaN(Number(target));
  if (!isNum || Number(target) > 9999) { el.textContent = target; return; }
  const end = Number(target);
  const dur = 600;
  const start = performance.now();
  function step(now) {
    const progress = Math.min((now - start) / dur, 1);
    const eased = 1 - Math.pow(1 - progress, 3);
    el.textContent = Math.round(eased * end);
    if (progress < 1) requestAnimationFrame(step);
  }
  requestAnimationFrame(step);
}

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  API CALL                                                                   */
/* ═══════════════════════════════════════════════════════════════════════════ */

async function solve(modeOverride) {
  if (!validate()) return;

  const { coins, amount } = parseInputs();
  const mode = modeOverride || currentMode;

  // Set loading state
  setBtnLoading(btnSolveMin,  true);
  setBtnLoading(btnSolveWays, true);
  setBtnLoading(btnSolveAll,  true);

  try {
    const res = await fetch(`${API_BASE}/api/solve`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ coins, amount, mode }),
    });

    const data = await res.json();

    if (!res.ok || data.error) {
      showToast("error", "Error", data.error || "Server returned an error.");
      return;
    }

    showResults(data);
    showToast("success", "Done!", `Solved in ${(data.timeMs ?? 0).toFixed(3)} ms.`);

  } catch (err) {
    showToast("error", "Connection Error",
      "Cannot reach the server. Make sure app.py is running on port 5000.");
  } finally {
    setBtnLoading(btnSolveMin,  false);
    setBtnLoading(btnSolveWays, false);
    setBtnLoading(btnSolveAll,  false);
  }
}

/* ── Button loading state ─────────────────────────────────────────────────── */
function setBtnLoading(btn, loading) {
  if (!btn) return;
  btn.classList.toggle("loading", loading);
  btn.disabled = loading;
}

/* ── Button click listeners ──────────────────────────────────────────────── */
btnSolveMin?.addEventListener("click",  () => solve("min"));
btnSolveWays?.addEventListener("click", () => solve("ways"));
btnSolveAll?.addEventListener("click",  () => solve("both"));

/* ── Reset ───────────────────────────────────────────────────────────────── */
btnReset?.addEventListener("click", () => {
  inputNumCoins.value   = "";
  inputCoinValues.value = "";
  inputAmount.value     = "";
  coinTagsEl.innerHTML  = "";
  [errNumCoins, errCoinValues, errAmount].forEach(clearErr);
  [inputNumCoins, inputCoinValues, inputAmount].forEach(el => el?.classList.remove("error"));

  placeholder?.classList.remove("hidden");
  resultsInner?.classList.add("hidden");
  if (timeBar) timeBar.style.width = "0%";
  lastResult = null;
  showToast("success", "Reset", "All inputs cleared.");
});

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  TOAST                                                                      */
/* ═══════════════════════════════════════════════════════════════════════════ */

function showToast(type, title, msg) {
  if (!toastEl) return;
  const icon = type === "success" ? "✅" : "❌";
  toastEl.className = `show ${type}`;
  toastEl.innerHTML = `
    <span class="toast-icon">${icon}</span>
    <div class="toast-body">
      <div class="toast-title">${title}</div>
      <div class="toast-msg">${msg}</div>
    </div>
  `;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toastEl.classList.remove("show"), 4000);
}

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  EXPORT AS PDF                                                              */
/* ═══════════════════════════════════════════════════════════════════════════ */

btnExport?.addEventListener("click", () => {
  if (!lastResult) {
    showToast("error", "Nothing to Export", "Solve a problem first.");
    return;
  }

  // Check if html2pdf is loaded
  if (typeof html2pdf === "undefined") {
    showToast("error", "PDF Library Missing",
      "html2pdf.js is not loaded. Check your internet connection.");
    return;
  }

  const el = resultsInner;
  const opt = {
    margin:       [0.5, 0.5, 0.5, 0.5],
    filename:     `coin_change_result_amt${lastResult.amount}.pdf`,
    image:        { type: "jpeg", quality: 0.98 },
    html2canvas:  { scale: 2, useCORS: true },
    jsPDF:        { unit: "in", format: "a4", orientation: "portrait" },
  };

  showToast("success", "Exporting…", "Generating your PDF.");
  html2pdf().set(opt).from(el).save()
    .then(() => showToast("success", "PDF Saved!", "Check your Downloads folder."))
    .catch(() => showToast("error", "Export Failed", "Try again."));
});

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  EXAMPLE PRESETS                                                            */
/* ═══════════════════════════════════════════════════════════════════════════ */

$$(".preset-btn").forEach(btn => {
  btn.addEventListener("click", () => {
    const coins  = btn.dataset.coins;
    const amount = btn.dataset.amount;
    inputNumCoins.value   = coins.split(",").length;
    inputCoinValues.value = coins;
    inputAmount.value     = amount;
    renderCoinTags(coins);
    showToast("success", "Preset Loaded", `Coins: [${coins}], Amount: ${amount}`);
  });
});

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  KEYBOARD SHORTCUT                                                          */
/* ═══════════════════════════════════════════════════════════════════════════ */

document.addEventListener("keydown", (e) => {
  if ((e.ctrlKey || e.metaKey) && e.key === "Enter") solve(currentMode);
});

/* ═══════════════════════════════════════════════════════════════════════════ */
/*  INIT                                                                       */
/* ═══════════════════════════════════════════════════════════════════════════ */

(function init() {
  initTheme();

  // Activate first tab by default
  tabBtns[0]?.click();

  // Default mode
  document.querySelector(`.mode-btn[data-mode="both"]`)?.classList.add("active");

  console.log("%c Coin Change Solver ", "background:#6c63ff;color:#fff;font-size:14px;border-radius:4px;padding:2px 8px;font-weight:700;");
  console.log("Press Ctrl+Enter to solve quickly.");
})();
