"use strict";

const REPOSITORY_URL = "https://github.com/FAIZANMUHAMMAD-311/oopx-2026-mine-sweeper-coursework";
const STORAGE_KEY = "faizan-minesweeper-save-v1";

const PRESETS = {
  beginner: { rows: 9, cols: 9, mines: 10 },
  intermediate: { rows: 16, cols: 16, mines: 40 },
  expert: { rows: 16, cols: 30, mines: 99 },
};

function createGrid(rows, cols) {
  return Array.from({ length: rows }, () =>
    Array.from({ length: cols }, () => ({
      mine: false,
      flag: false,
      open: false,
      count: 0,
      exploded: false,
    })),
  );
}

function isInside(rows, cols, row, col) {
  return row >= 0 && row < rows && col >= 0 && col < cols;
}

function neighbours(rows, cols, row, col) {
  const cells = [];

  for (let nextRow = row - 1; nextRow <= row + 1; nextRow += 1) {
    for (let nextCol = col - 1; nextCol <= col + 1; nextCol += 1) {
      if (
        (nextRow !== row || nextCol !== col) &&
        isInside(rows, cols, nextRow, nextCol)
      ) {
        cells.push([nextRow, nextCol]);
      }
    }
  }

  return cells;
}

function placeMines(grid, rows, cols, mineCount, safeRow, safeCol) {
  const excluded = new Set(
    [[safeRow, safeCol], ...neighbours(rows, cols, safeRow, safeCol)]
      .map(([row, col]) => `${row}:${col}`),
  );

  let candidates = [];

  for (let row = 0; row < rows; row += 1) {
    for (let col = 0; col < cols; col += 1) {
      if (!excluded.has(`${row}:${col}`)) {
        candidates.push([row, col]);
      }
    }
  }

  if (candidates.length < mineCount) {
    candidates = [];

    for (let row = 0; row < rows; row += 1) {
      for (let col = 0; col < cols; col += 1) {
        if (row !== safeRow || col !== safeCol) {
          candidates.push([row, col]);
        }
      }
    }
  }

  for (let index = candidates.length - 1; index > 0; index -= 1) {
    const randomIndex = Math.floor(Math.random() * (index + 1));

    [candidates[index], candidates[randomIndex]] = [
      candidates[randomIndex],
      candidates[index],
    ];
  }

  for (const [row, col] of candidates.slice(0, mineCount)) {
    grid[row][col].mine = true;
  }

  for (let row = 0; row < rows; row += 1) {
    for (let col = 0; col < cols; col += 1) {
      if (grid[row][col].mine) {
        continue;
      }

      grid[row][col].count = neighbours(rows, cols, row, col)
        .filter(([nextRow, nextCol]) => grid[nextRow][nextCol].mine)
        .length;
    }
  }
}

function revealSafeArea(grid, rows, cols, startRow, startCol) {
  const queue = [[startRow, startCol]];
  const queued = new Set([`${startRow}:${startCol}`]);
  let opened = 0;

  while (queue.length > 0) {
    const [row, col] = queue.shift();
    const cell = grid[row][col];

    if (cell.open || cell.flag || cell.mine) {
      continue;
    }

    cell.open = true;
    opened += 1;

    if (cell.count === 0) {
      for (const [nextRow, nextCol] of neighbours(rows, cols, row, col)) {
        const key = `${nextRow}:${nextCol}`;

        if (!queued.has(key)) {
          queued.add(key);
          queue.push([nextRow, nextCol]);
        }
      }
    }
  }

  return opened;
}

const game = {
  rows: 9,
  cols: 9,
  mineCount: 10,
  grid: [],
  mode: "open",
  active: false,
  won: false,
  started: false,
  opened: 0,
  flags: 0,
  elapsed: 0,
  timerId: null,
  startedAt: null,
};

function initializeBrowserGame() {
  const setupForm = document.querySelector("#setup-form");
  const difficulty = document.querySelector("#difficulty");
  const customFields = document.querySelector("#custom-fields");
  const rowsInput = document.querySelector("#rows");
  const colsInput = document.querySelector("#cols");
  const minesInput = document.querySelector("#mine-count");
  const setupError = document.querySelector("#setup-error");

  const openModeButton = document.querySelector("#open-mode-button");
  const flagModeButton = document.querySelector("#flag-mode-button");
  const saveButton = document.querySelector("#save-button");
  const loadButton = document.querySelector("#load-button");
  const resetButton = document.querySelector("#reset-button");
  const clearLogButton = document.querySelector("#clear-log-button");

  const boardElement = document.querySelector("#board");
  const modePill = document.querySelector("#mode-pill");
  const moveMessage = document.querySelector("#move-message");
  const statusText = document.querySelector("#status-text");
  const timerText = document.querySelector("#timer-text");
  const minesText = document.querySelector("#mines-text");
  const flagsText = document.querySelector("#flags-text");
  const openedText = document.querySelector("#opened-text");
  const gameLog = document.querySelector("#game-log");

  const resultBanner = document.querySelector("#result-banner");
  const resultMark = document.querySelector("#result-mark");
  const resultTitle = document.querySelector("#result-title");
  const resultCopy = document.querySelector("#result-copy");
  const resultRestartButton = document.querySelector("#result-restart-button");
  const repositoryButton = document.querySelector("#repository-button");

  function configureRepositoryButton() {
    if (!REPOSITORY_URL) {
      return;
    }

    repositoryButton.href = REPOSITORY_URL;
    repositoryButton.hidden = false;
  }

  function formatTime(seconds) {
    return `${seconds} ${seconds === 1 ? "second" : "seconds"}`;
  }

  function currentElapsed() {
    if (!game.started || game.startedAt === null) {
      return game.elapsed;
    }

    return game.elapsed + Math.floor((Date.now() - game.startedAt) / 1000);
  }

  function updateTimer() {
    timerText.textContent = formatTime(currentElapsed());
  }

  function startTimer() {
    if (game.timerId !== null || !game.active) {
      return;
    }

    game.startedAt = Date.now();
    game.timerId = window.setInterval(updateTimer, 250);
  }

  function stopTimer() {
    if (game.startedAt !== null) {
      game.elapsed = currentElapsed();
      game.startedAt = null;
    }

    if (game.timerId !== null) {
      window.clearInterval(game.timerId);
      game.timerId = null;
    }

    updateTimer();
  }

  function resetLog(message = "A new game has started.") {
    gameLog.replaceChildren();

    const item = document.createElement("li");
    item.className = "empty-log";
    item.textContent = message;

    gameLog.append(item);
  }

  function addLog(message) {
    const placeholder = gameLog.querySelector(".empty-log");

    if (placeholder) {
      placeholder.remove();
    }

    const item = document.createElement("li");
    item.textContent = message;

    gameLog.append(item);
    gameLog.scrollTop = gameLog.scrollHeight;
  }

  function updateInfo() {
    statusText.textContent = game.active
      ? game.started
        ? "In progress"
        : "Waiting for first move"
      : game.won
        ? "Won"
        : game.grid.length > 0
          ? "Game over"
          : "Ready";

    minesText.textContent = String(game.mineCount);
    flagsText.textContent = `${game.flags} / ${game.mineCount}`;
    openedText.textContent = String(game.opened);

    updateTimer();
  }

  function setMode(mode) {
    game.mode = mode;

    const open = mode === "open";

    openModeButton.classList.toggle("active", open);
    flagModeButton.classList.toggle("active", !open);

    openModeButton.setAttribute("aria-pressed", String(open));
    flagModeButton.setAttribute("aria-pressed", String(!open));

    modePill.textContent = open ? "Open mode" : "Flag mode";
  }

  function readConfiguration() {
    const selected = difficulty.value;

    if (selected !== "custom") {
      return { ...PRESETS[selected] };
    }

    const rows = Number(rowsInput.value);
    const cols = Number(colsInput.value);
    const mines = Number(minesInput.value);

    if (!Number.isInteger(rows) || rows < 5 || rows > 20) {
      throw new Error("Rows must be a whole number from 5 to 20.");
    }

    if (!Number.isInteger(cols) || cols < 5 || cols > 30) {
      throw new Error("Columns must be a whole number from 5 to 30.");
    }

    if (!Number.isInteger(mines) || mines < 1 || mines >= rows * cols) {
      throw new Error("Mines must be at least 1 and fewer than the total cells.");
    }

    return { rows, cols, mines };
  }

  function hideResult() {
    resultBanner.hidden = true;
    resultBanner.classList.remove("loss-result");
  }

  function renderBoard() {
    boardElement.replaceChildren();
    boardElement.classList.remove("empty-board");
    boardElement.style.gridTemplateColumns = `repeat(${game.cols}, 32px)`;

    for (let row = 0; row < game.rows; row += 1) {
      for (let col = 0; col < game.cols; col += 1) {
        const cell = game.grid[row][col];
        const button = document.createElement("button");

        button.type = "button";
        button.className = "mine-cell";
        button.dataset.row = String(row);
        button.dataset.col = String(col);
        button.setAttribute("role", "gridcell");

        if (cell.open) {
          button.classList.add("open");

          if (cell.mine) {
            button.classList.add("mine");
            button.textContent = "✹";
          }
          else if (cell.count > 0) {
            button.dataset.count = String(cell.count);
            button.textContent = String(cell.count);
          }
        }
        else if (cell.flag) {
          button.classList.add("flagged");
          button.textContent = "⚑";
        }

        if (cell.exploded) {
          button.classList.add("exploded");
        }

        if (!game.active && !game.won && cell.flag && !cell.mine) {
          button.classList.add("wrong-flag");
          button.textContent = "×";
        }

        let label = `Covered cell, row ${row + 1}, column ${col + 1}`;

        if (cell.flag) {
          label = `Flagged cell, row ${row + 1}, column ${col + 1}`;
        }

        if (cell.open && !cell.mine) {
          label = cell.count === 0
            ? `Open empty cell, row ${row + 1}, column ${col + 1}`
            : `Open cell with ${cell.count} neighbouring mines, row ${row + 1}, column ${col + 1}`;
        }

        if (cell.open && cell.mine) {
          label = `Mine, row ${row + 1}, column ${col + 1}`;
        }

        button.setAttribute("aria-label", label);
        button.disabled = !game.active || cell.open;

        button.addEventListener("click", () => {
          if (game.mode === "flag") {
            toggleFlag(row, col);
          }
          else {
            openCell(row, col);
          }
        });

        button.addEventListener("contextmenu", (event) => {
          event.preventDefault();
          toggleFlag(row, col);
        });

        boardElement.append(button);
      }
    }

    updateInfo();
  }

  function revealMines(explodedRow, explodedCol) {
    for (let row = 0; row < game.rows; row += 1) {
      for (let col = 0; col < game.cols; col += 1) {
        if (game.grid[row][col].mine) {
          game.grid[row][col].open = true;
        }
      }
    }

    if (isInside(game.rows, game.cols, explodedRow, explodedCol)) {
      game.grid[explodedRow][explodedCol].exploded = true;
    }
  }

  function showResult(won) {
    resultBanner.hidden = false;
    resultBanner.classList.toggle("loss-result", !won);

    resultMark.textContent = won ? "✓" : "!";
    resultTitle.textContent = won ? "Minefield Cleared!" : "Mine Triggered";
    resultCopy.textContent = won
      ? `You opened every safe cell in ${formatTime(game.elapsed)}.`
      : "A mine was opened. Review the board and start another game.";

    window.requestAnimationFrame(() => resultRestartButton.focus());
  }

  function finishGame(won, explodedRow = -1, explodedCol = -1) {
    game.active = false;
    game.won = won;

    stopTimer();

    if (!won) {
      revealMines(explodedRow, explodedCol);
    }

    moveMessage.textContent = won
      ? "You cleared every safe cell."
      : "A mine was triggered.";

    addLog(
      won
        ? `Minefield cleared in ${formatTime(game.elapsed)}.`
        : `Mine triggered at row ${explodedRow + 1}, column ${explodedCol + 1}.`,
    );

    renderBoard();
    showResult(won);
  }

  function checkWin() {
    return game.opened === game.rows * game.cols - game.mineCount;
  }

  function toggleFlag(row, col) {
    if (!game.active) {
      return;
    }

    const cell = game.grid[row][col];

    if (cell.open) {
      return;
    }

    cell.flag = !cell.flag;
    game.flags += cell.flag ? 1 : -1;

    addLog(
      `${cell.flag ? "Flag placed" : "Flag removed"} at row ${row + 1}, column ${col + 1}.`,
    );

    renderBoard();
  }

  function openCell(row, col) {
    if (!game.active) {
      return;
    }

    const cell = game.grid[row][col];

    if (cell.open || cell.flag) {
      return;
    }

    if (!game.started) {
      placeMines(game.grid, game.rows, game.cols, game.mineCount, row, col);

      game.started = true;
      startTimer();

      addLog("The first safe cell was opened and the timer started.");
    }

    if (cell.mine) {
      cell.open = true;
      finishGame(false, row, col);
      return;
    }

    const openedNow = revealSafeArea(
      game.grid,
      game.rows,
      game.cols,
      row,
      col,
    );

    game.opened += openedNow;

    addLog(
      openedNow === 1
        ? `Opened row ${row + 1}, column ${col + 1}.`
        : `Opened ${openedNow} connected safe cells.`,
    );

    if (checkWin()) {
      finishGame(true);
      return;
    }

    moveMessage.textContent =
      "Continue opening safe cells or flag suspected mines.";

    renderBoard();
  }

  function startNewGame(configuration) {
    stopTimer();

    game.rows = configuration.rows;
    game.cols = configuration.cols;
    game.mineCount = configuration.mines;
    game.grid = createGrid(game.rows, game.cols);
    game.active = true;
    game.won = false;
    game.started = false;
    game.opened = 0;
    game.flags = 0;
    game.elapsed = 0;
    game.startedAt = null;

    setupError.hidden = true;
    saveButton.disabled = false;
    resetButton.disabled = false;
    clearLogButton.disabled = false;

    setMode("open");
    hideResult();
    resetLog();

    moveMessage.textContent =
      "Open any cell to begin. Your first opened cell is safe.";

    renderBoard();
  }

  function saveGame() {
    if (game.grid.length === 0) {
      return;
    }

    const payload = {
      version: 1,
      rows: game.rows,
      cols: game.cols,
      mineCount: game.mineCount,
      grid: game.grid,
      mode: game.mode,
      active: game.active,
      won: game.won,
      started: game.started,
      opened: game.opened,
      flags: game.flags,
      elapsed: currentElapsed(),
    };

    localStorage.setItem(STORAGE_KEY, JSON.stringify(payload));

    moveMessage.textContent = "Game saved in this browser.";
    addLog("Game saved.");
  }

  function loadGame() {
    try {
      const raw = localStorage.getItem(STORAGE_KEY);

      if (!raw) {
        throw new Error("No saved game was found.");
      }

      const saved = JSON.parse(raw);

      if (
        saved.version !== 1 ||
        !Number.isInteger(saved.rows) ||
        !Number.isInteger(saved.cols) ||
        !Number.isInteger(saved.mineCount) ||
        !Array.isArray(saved.grid) ||
        saved.grid.length !== saved.rows ||
        saved.grid.some((row) => !Array.isArray(row) || row.length !== saved.cols)
      ) {
        throw new Error("The saved game is invalid.");
      }

      stopTimer();

      game.rows = saved.rows;
      game.cols = saved.cols;
      game.mineCount = saved.mineCount;
      game.grid = saved.grid;
      game.mode = saved.mode === "flag" ? "flag" : "open";
      game.active = Boolean(saved.active);
      game.won = Boolean(saved.won);
      game.started = Boolean(saved.started);
      game.opened = Number(saved.opened) || 0;
      game.flags = Number(saved.flags) || 0;
      game.elapsed = Number(saved.elapsed) || 0;
      game.startedAt = null;

      saveButton.disabled = false;
      resetButton.disabled = false;
      clearLogButton.disabled = false;

      setMode(game.mode);
      hideResult();
      resetLog("Saved game loaded.");

      moveMessage.textContent = game.active
        ? "Saved game loaded. Continue the minefield."
        : game.won
          ? "Loaded a completed winning game."
          : "Loaded a completed game.";

      if (game.active && game.started) {
        startTimer();
      }

      renderBoard();

      if (!game.active) {
        showResult(game.won);
      }
    }
    catch (error) {
      setupError.textContent = error instanceof Error
        ? error.message
        : "Unable to load the saved game.";

      setupError.hidden = false;
    }
  }

  difficulty.addEventListener("change", () => {
    customFields.hidden = difficulty.value !== "custom";

    if (difficulty.value !== "custom") {
      const preset = PRESETS[difficulty.value];

      rowsInput.value = String(preset.rows);
      colsInput.value = String(preset.cols);
      minesInput.value = String(preset.mines);
    }
  });

  setupForm.addEventListener("submit", (event) => {
    event.preventDefault();

    try {
      startNewGame(readConfiguration());
    }
    catch (error) {
      setupError.textContent = error instanceof Error
        ? error.message
        : "Unable to start the game.";

      setupError.hidden = false;
    }
  });

  openModeButton.addEventListener("click", () => setMode("open"));
  flagModeButton.addEventListener("click", () => setMode("flag"));
  saveButton.addEventListener("click", saveGame);
  loadButton.addEventListener("click", loadGame);

  resetButton.addEventListener("click", () => {
    if (game.grid.length === 0) {
      return;
    }

    startNewGame({
      rows: game.rows,
      cols: game.cols,
      mines: game.mineCount,
    });
  });

  resultRestartButton.addEventListener("click", () => resetButton.click());
  clearLogButton.addEventListener("click", () => resetLog("Activity cleared."));

  configureRepositoryButton();
  updateInfo();
}

if (typeof document !== "undefined") {
  window.addEventListener("DOMContentLoaded", initializeBrowserGame);
}

if (typeof module !== "undefined" && module.exports) {
  module.exports = {
    createGrid,
    isInside,
    neighbours,
    placeMines,
    revealSafeArea,
  };
}
