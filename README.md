# 🪙 Coin Change Problem Solver
### Dynamic Programming in C · Flask REST API · Premium Web UI

---

## 📁 Project Structure

```
project2/
├── index.html        ← Frontend UI (HTML5, semantic, accessible)
├── style.css         ← Glassmorphism design system
├── script.js         ← Frontend logic (validation, API calls, DP table render)
├── coinchange.c      ← C backend (DP algorithms, JSON I/O)
├── app.py            ← Python/Flask REST API bridge
├── requirements.txt  ← Python dependencies
├── .gitignore        ← Version control exclusions
└── README.md         ← This file
```

---

## 🚀 Quick Start

### Step 1 — Install Python dependencies
```bash
pip install -r requirements.txt
```

### Step 2 — Start the Flask server
```bash
python app.py
```
> The server **auto-compiles** `coinchange.c` on startup using `gcc`.  
> If GCC is not found, compile manually (Step 3) before starting.

### Step 3 — (Optional) Manually compile the C program
```bash
# Windows (MinGW / GCC)
gcc -O2 -o coinchange.exe coinchange.c

# Linux / macOS
gcc -O2 -o coinchange coinchange.c -lm
```

### Step 4 — Open your browser
```
http://localhost:5000
```

---

## 🧮 Algorithms

### 1. Minimum Coins (Bottom-Up DP)

**Recurrence:**
```
dp[0] = 0
dp[j] = min(dp[j], dp[j - coin[i]] + 1)   for each coin[i] ≤ j
```

| Complexity | Value |
|---|---|
| **Time** | `O(n × amount)` |
| **Space** | `O(amount)` — 1-D rolling array |

**Backtracking:** A `parent[]` array records which coin was used at each step, enabling full coin-path reconstruction.

---

### 2. Total Number of Ways (Unbounded Knapsack)

**Recurrence:**
```
dp[0] = 1
dp[j] += dp[j - coin[i]]   for each coin[i] ≤ j
```

> **Key insight:** Outer loop over coins, inner over amounts → counts **combinations** (not permutations).

| Complexity | Value |
|---|---|
| **Time** | `O(n × amount)` |
| **Space** | `O(amount)` |

---

### 3. Greedy (For Comparison Only)

Picks the largest coin ≤ remaining amount at each step.  
**Not always optimal.** Classic counter-example:

| Coins | Amount | Greedy | DP (optimal) |
|-------|--------|--------|--------------|
| [1, 3, 4] | 6 | {4, 1, 1} = **3 coins** | {3, 3} = **2 coins** ✅ |

---

## 🏗 Architecture

```
Browser (HTML / CSS / JS)
     │
     │  POST /api/solve  { coins, amount, mode }
     ▼
Flask Bridge  (app.py — port 5000)
     │
     │  subprocess.run(coinchange.exe, stdin=JSON)
     ▼
C Binary  (coinchange.exe / coinchange)
     │
     │  stdout → JSON result
     ▼
Flask → HTTP JSON Response → Browser
```

---

## 🎨 Frontend Features

| Feature | Description |
|---------|-------------|
| **Glassmorphism UI** | Blurred glass cards with gradient borders |
| **Dark / Light Mode** | Toggle with `localStorage` persistence |
| **Preset Buttons** | US Coins, Euro Coins, Classic DP, Impossible case |
| **Live Coin Tags** | Real-time coin tag preview as you type |
| **DP Table** | Scrollable table with highlighted target column |
| **Greedy Comparison** | Side-by-side DP vs Greedy result card |
| **Animated Counters** | Numbers count up on result display |
| **Export to PDF** | `html2pdf.js` generates a PDF of results |
| **Loading States** | Spinner on buttons during API call |
| **Keyboard Shortcut** | `Ctrl + Enter` to solve |
| **Toast Notifications** | Success / error feedback toasts |
| **Responsive** | Works on mobile, tablet, and desktop |

---

## 📡 API Reference

### `POST /api/solve`

**Request Body:**
```json
{
  "coins":  [1, 5, 10, 25],
  "amount": 41,
  "mode":   "both"
}
```

| Field | Type | Options |
|-------|------|---------|
| `coins` | `int[]` | At least one positive integer; max 200 values |
| `amount` | `int` | `0` – `100000` |
| `mode` | `string` | `"min"` · `"ways"` · `"both"` |

**Response (`"both"` mode):**
```json
{
  "mode":           "both",
  "amount":         41,
  "n":              4,
  "minCoins":       4,
  "chosenCoins":    [25, 10, 5, 1],
  "totalWays":      31,
  "greedyCoins":    4,
  "greedyChosen":   [25, 10, 5, 1],
  "dpMinTable":     [...],
  "dpWaysTable":    [...],
  "timeMs":         0.0001,
  "timeComplexity": "O(n * amount)",
  "spaceComplexity":"O(amount)",
  "serverTimeMs":   8.123,
  "coins":          [1, 5, 10, 25]
}
```

### `GET /api/health`
Returns `{ "status": "ok", "platform": "Windows" }` — used to verify the server is running.

---

## ⚠️ Limitations

| Constraint | Limit |
|------------|-------|
| Maximum target amount | **100,000** |
| Maximum coin denominations | **200** |
| DP table display cap | **201 entries** (browser performance) |
| `totalWays` integer size | `long long` (may overflow for very large inputs) |

---

## 🛠 Prerequisites

| Tool | Version | Purpose |
|------|---------|---------|
| Python | ≥ 3.8 | Run Flask server |
| GCC | Any recent | Compile `coinchange.c` |
| Modern browser | Chrome / Firefox / Edge | Run the frontend |

---

## 📄 License

This project is for academic purposes (Design & Analysis of Algorithms — 4th Semester).
