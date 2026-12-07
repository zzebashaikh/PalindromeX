/**
 * PalindromeX frontend (Phase 3.3–3.5)
 *
 * Visualises JSON returned by the local bridge → C++ analyze_json.
 * Does NOT implement Manacher's algorithm. LPS, d1, d2 and walkthrough
 * steps are never computed in JavaScript — only rendered from the API.
 */

(() => {
  "use strict";

  const ANALYZE_URL = "/analyze";
  const MAX_DISPLAY_CELLS = 500;
  const PLAYBACK_MS = 750;

  const inputEl = document.getElementById("input-text");
  const charCountEl = document.getElementById("char-count-value");
  const analyzeBtn = document.getElementById("analyze-btn");
  const clearBtn = document.getElementById("clear-btn");
  const statusEl = document.getElementById("status-message");
  const traceToggle = document.getElementById("trace-toggle");

  const resultsPanel = document.getElementById("results-panel");
  const charPanel = document.getElementById("char-panel");
  const oddPanel = document.getElementById("odd-panel");
  const evenPanel = document.getElementById("even-panel");
  const complexityPanel = document.getElementById("complexity-panel");
  const walkthroughPanel = document.getElementById("walkthrough-panel");

  const resultLps = document.getElementById("result-lps");
  const resultStart = document.getElementById("result-start");
  const resultLength = document.getElementById("result-length");
  const resultInput = document.getElementById("result-input");

  const charStrip = document.getElementById("char-strip");
  const oddStrip = document.getElementById("odd-strip");
  const evenStrip = document.getElementById("even-strip");

  const complexityTime = document.getElementById("complexity-time");
  const complexitySpace = document.getElementById("complexity-space");
  const complexityN = document.getElementById("complexity-n");

  const stepPrev = document.getElementById("step-prev");
  const stepNext = document.getElementById("step-next");
  const stepPlay = document.getElementById("step-play");
  const stepReset = document.getElementById("step-reset");
  const stepCurrentEl = document.getElementById("step-current");
  const stepTotalEl = document.getElementById("step-total");
  const stepPassEl = document.getElementById("step-pass");
  const stepProgress = document.getElementById("step-progress");

  const stepCenter = document.getElementById("step-center");
  const stepMirror = document.getElementById("step-mirror");
  const stepRadiusBefore = document.getElementById("step-radius-before");
  const stepRadiusAfter = document.getElementById("step-radius-after");
  const stepExpansions = document.getElementById("step-expansions");
  const stepReused = document.getElementById("step-reused");
  const stepLrBefore = document.getElementById("step-lr-before");
  const stepLrAfter = document.getElementById("step-lr-after");
  const stepExtended = document.getElementById("step-extended");
  const stepFinalLps = document.getElementById("step-final-lps");
  const stepExplored = document.getElementById("step-explored");
  const stepExplanation = document.getElementById("step-explanation");

  /** Monotonic request id so stale responses cannot overwrite newer ones. */
  let latestRequestId = 0;
  /** Optional AbortController for the in-flight fetch. */
  let activeController = null;

  /** Latest analysis payload used by the walkthrough (from C++ only). */
  let analysisState = null;
  let steps = [];
  let stepIndex = 0;
  let playTimer = null;

  function updateCharCount() {
    charCountEl.textContent = String(inputEl.value.length);
  }

  function setStatus(message, kind) {
    statusEl.textContent = message || "";
    statusEl.classList.remove("is-error", "is-ok", "is-loading");
    if (kind) {
      statusEl.classList.add(`is-${kind}`);
    }
  }

  function setLoading(isLoading) {
    analyzeBtn.disabled = isLoading;
    analyzeBtn.textContent = isLoading ? "Analyzing…" : "Analyze";
    analyzeBtn.setAttribute("aria-busy", isLoading ? "true" : "false");
  }

  function stopPlayback() {
    if (playTimer !== null) {
      clearInterval(playTimer);
      playTimer = null;
    }
    stepPlay.textContent = "Play";
    stepPlay.setAttribute("aria-label", "Play walkthrough");
    stepPlay.setAttribute("aria-pressed", "false");
  }

  function resetWalkthroughState() {
    stopPlayback();
    steps = [];
    stepIndex = 0;
    analysisState = null;
    walkthroughPanel.hidden = true;
    clearStepFields();
    clearWalkthroughHighlights();
  }

  function hideAnalysisPanels() {
    resultsPanel.hidden = true;
    charPanel.hidden = true;
    oddPanel.hidden = true;
    evenPanel.hidden = true;
    complexityPanel.hidden = true;
    resetWalkthroughState();
  }

  function displayGlyph(ch) {
    if (ch === " ") {
      return { text: "·", special: true, title: "space" };
    }
    if (ch === "\t") {
      return { text: "⇥", special: true, title: "tab" };
    }
    if (ch === "\n") {
      return { text: "↵", special: true, title: "newline" };
    }
    if (ch === "\r") {
      return { text: "␍", special: true, title: "carriage return" };
    }
    if (ch === "") {
      return { text: "∅", special: true, title: "empty" };
    }
    return { text: ch, special: false, title: ch };
  }

  function isInLpsRange(index, startIndex, length) {
    return length > 0 && index >= startIndex && index < startIndex + length;
  }

  function maxRadius(values) {
    let max = 0;
    for (const v of values) {
      if (v > max) {
        max = v;
      }
    }
    return max;
  }

  function barHeightPx(value, maxValue) {
    if (maxValue <= 0 || value <= 0) {
      return value > 0 ? 4 : 2;
    }
    const ratio = value / maxValue;
    return Math.max(4, Math.round(ratio * 36));
  }

  function renderCharacterStrip(input, startIndex, length) {
    charStrip.replaceChildren();

    if (input.length === 0) {
      const empty = document.createElement("div");
      empty.className = "cell";
      empty.setAttribute("role", "listitem");
      empty.dataset.index = "-1";
      empty.innerHTML =
        '<span class="cell-index">—</span>' +
        '<span class="cell-char is-special" title="empty input">∅</span>';
      charStrip.appendChild(empty);
      return;
    }

    const limit = Math.min(input.length, MAX_DISPLAY_CELLS);
    for (let i = 0; i < limit; i += 1) {
      const ch = input[i];
      const glyph = displayGlyph(ch);
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.setAttribute("role", "listitem");
      cell.dataset.index = String(i);
      if (isInLpsRange(i, startIndex, length)) {
        cell.classList.add("is-lps");
      }

      const indexSpan = document.createElement("span");
      indexSpan.className = "cell-index";
      indexSpan.textContent = String(i);

      const charSpan = document.createElement("span");
      charSpan.className = "cell-char" + (glyph.special ? " is-special" : "");
      charSpan.textContent = glyph.text;
      charSpan.title = `index ${i}: ${glyph.title}`;

      cell.append(indexSpan, charSpan);
      charStrip.appendChild(cell);
    }

    if (input.length > MAX_DISPLAY_CELLS) {
      const note = document.createElement("p");
      note.className = "panel-sub";
      note.textContent = `Showing first ${MAX_DISPLAY_CELLS} of ${input.length} characters.`;
      charStrip.appendChild(note);
    }
  }

  function renderOddRadii(oddRadii, startIndex, length) {
    oddStrip.replaceChildren();
    const max = maxRadius(oddRadii);
    const limit = Math.min(oddRadii.length, MAX_DISPLAY_CELLS);

    for (let i = 0; i < limit; i += 1) {
      const radius = oddRadii[i];
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.setAttribute("role", "listitem");
      if (isInLpsRange(i, startIndex, length)) {
        cell.classList.add("is-lps");
      }

      const track = document.createElement("div");
      track.className = "bar-track";
      const fill = document.createElement("div");
      fill.className = "bar-fill";
      fill.style.height = `${barHeightPx(radius, max)}px`;
      track.appendChild(fill);

      const indexSpan = document.createElement("span");
      indexSpan.className = "cell-index";
      indexSpan.textContent = String(i);

      const valueSpan = document.createElement("span");
      valueSpan.className = "cell-value";
      valueSpan.textContent = String(radius);
      valueSpan.title = `d1[${i}] = ${radius}; odd length = ${2 * radius - 1}`;

      cell.append(track, indexSpan, valueSpan);
      oddStrip.appendChild(cell);
    }
  }

  function renderEvenRadii(evenRadii) {
    evenStrip.replaceChildren();
    const max = maxRadius(evenRadii);
    const limit = Math.min(evenRadii.length, MAX_DISPLAY_CELLS);

    for (let i = 0; i < limit; i += 1) {
      const radius = evenRadii[i];
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.setAttribute("role", "listitem");

      const track = document.createElement("div");
      track.className = "bar-track";
      const fill = document.createElement("div");
      fill.className = "bar-fill";
      fill.style.height = `${barHeightPx(radius, max)}px`;
      fill.style.opacity = radius === 0 ? "0.25" : "0.85";
      track.appendChild(fill);

      const gap = document.createElement("span");
      gap.className = "gap-label";
      gap.textContent = i === 0 ? "gap ∅" : `${i - 1}|${i}`;

      const indexSpan = document.createElement("span");
      indexSpan.className = "cell-index";
      indexSpan.textContent = `i=${i}`;

      const valueSpan = document.createElement("span");
      valueSpan.className = "cell-value";
      valueSpan.textContent = String(radius);
      valueSpan.title =
        i === 0
          ? `d2[0] = ${radius} (no left neighbour)`
          : `d2[${i}] = ${radius}; even length = ${2 * radius}`;

      cell.append(track, gap, indexSpan, valueSpan);
      evenStrip.appendChild(cell);
    }
  }

  function clearWalkthroughHighlights() {
    charStrip.querySelectorAll(".cell").forEach((cell) => {
      cell.classList.remove(
        "is-window",
        "is-center",
        "is-mirror",
        "pass-odd",
        "pass-even"
      );
    });
  }

  /**
   * Highlight strip cells using fields from the selected C++ step only.
   * Window uses leftAfter/rightAfter (state after this centre).
   */
  function applyWalkthroughHighlights(step) {
    clearWalkthroughHighlights();
    if (!step) {
      return;
    }

    const passClass = step.pass === "even" ? "pass-even" : "pass-odd";
    const left = step.leftAfter;
    const right = step.rightAfter;

    charStrip.querySelectorAll(".cell[data-index]").forEach((cell) => {
      const index = Number(cell.dataset.index);
      if (Number.isNaN(index) || index < 0) {
        return;
      }

      if (right >= left && index >= left && index <= right) {
        cell.classList.add("is-window");
      }

      if (step.pass === "odd" && index === step.center) {
        cell.classList.add("is-center", passClass);
      }

      // Even centre sits in the gap before index i; mark both neighbours when present.
      if (step.pass === "even") {
        if (index === step.center || index === step.center - 1) {
          if (index >= 0) {
            cell.classList.add("is-center", passClass);
          }
        }
      }

      if (step.mirror !== null && step.mirror !== undefined && index === step.mirror) {
        cell.classList.add("is-mirror", passClass);
      }
    });
  }

  /**
   * Slice the input using the recorded centre + radiusAfter from C++.
   * This is display-only (substring of known bounds), not a new algorithm.
   */
  function exploredSubstring(input, step) {
    const i = step.center;
    const radius = step.radiusAfter;
    if (step.pass === "odd") {
      if (radius <= 0) {
        return "";
      }
      const start = i - (radius - 1);
      const end = i + (radius - 1);
      return input.slice(start, end + 1);
    }
    // even
    if (radius <= 0) {
      return "(none)";
    }
    const start = i - radius;
    const end = i + radius - 1;
    return input.slice(start, end + 1);
  }

  function clearStepFields() {
    stepCurrentEl.textContent = "0";
    stepTotalEl.textContent = "0";
    stepPassEl.textContent = "—";
    stepPassEl.classList.remove("is-odd", "is-even");
    stepProgress.style.width = "0%";
    stepCenter.textContent = "—";
    stepMirror.textContent = "—";
    stepRadiusBefore.textContent = "—";
    stepRadiusAfter.textContent = "—";
    stepExpansions.textContent = "—";
    stepReused.textContent = "—";
    stepLrBefore.textContent = "—";
    stepLrAfter.textContent = "—";
    stepExtended.textContent = "—";
    stepFinalLps.textContent = "—";
    stepExplored.textContent = "—";
    stepExplanation.textContent =
      "Run an analysis with the walkthrough option enabled to load C++ steps.";
    stepPrev.disabled = true;
    stepNext.disabled = true;
    stepPlay.disabled = true;
    stepReset.disabled = true;
  }

  /**
   * Build explanation text strictly from the recorded event fields.
   */
  function buildExplanation(step) {
    const passLabel = step.pass === "odd" ? "odd-length (d1)" : "even-length (d2)";
    const parts = [];

    if (step.pass === "odd") {
      parts.push(
        `Centre ${step.center} is an ${passLabel} centre on a single character.`
      );
    } else if (step.center === 0) {
      parts.push(
        `Centre 0 is an ${passLabel} centre with no left neighbour (gap before the first character).`
      );
    } else {
      parts.push(
        `Centre ${step.center} is an ${passLabel} centre in the gap between indices ${step.center - 1} and ${step.center}.`
      );
    }

    if (step.reusedMirror && step.mirror !== null && step.mirror !== undefined) {
      parts.push(
        `Because the centre was inside the active window before processing ([${step.leftBefore}, ${step.rightBefore}]), the algorithm used mirror index ${step.mirror} and seeded radiusBefore = ${step.radiusBefore}.`
      );
    } else {
      parts.push(
        `No mirrored radius was reused (reusedMirror is false). The centre started outside the active window or had no applicable mirror; radiusBefore = ${step.radiusBefore}.`
      );
    }

    parts.push(
      `The expand loop recorded ${step.expansions} successful comparison(s), moving the radius from ${step.radiusBefore} to ${step.radiusAfter}.`
    );

    if (step.rightBoundaryExtended) {
      parts.push(
        `The right boundary was extended: [l,r] moved from [${step.leftBefore}, ${step.rightBefore}] to [${step.leftAfter}, ${step.rightAfter}].`
      );
    } else {
      parts.push(
        `The right boundary was not extended; [l,r] remained [${step.leftAfter}, ${step.rightAfter}] after this centre.`
      );
    }

    return parts.join(" ");
  }

  function updatePlayerControls() {
    const total = steps.length;
    const hasSteps = total > 0;
    stepPrev.disabled = !hasSteps || stepIndex <= 0;
    stepNext.disabled = !hasSteps || stepIndex >= total - 1;
    stepPlay.disabled = !hasSteps;
    stepReset.disabled = !hasSteps;
  }

  function showStep(index) {
    if (!analysisState || steps.length === 0) {
      clearStepFields();
      clearWalkthroughHighlights();
      return;
    }

    stepIndex = Math.max(0, Math.min(index, steps.length - 1));
    const step = steps[stepIndex];
    const input = analysisState.input;

    stepCurrentEl.textContent = String(stepIndex + 1);
    stepTotalEl.textContent = String(steps.length);
    stepPassEl.textContent = step.pass === "odd" ? "Odd pass (d1)" : "Even pass (d2)";
    stepPassEl.classList.toggle("is-odd", step.pass === "odd");
    stepPassEl.classList.toggle("is-even", step.pass === "even");

    const progress =
      steps.length <= 1 ? 100 : (stepIndex / (steps.length - 1)) * 100;
    stepProgress.style.width = `${progress}%`;

    stepCenter.textContent = String(step.center);
    stepMirror.textContent =
      step.mirror === null || step.mirror === undefined
        ? "Not applicable"
        : String(step.mirror);
    stepRadiusBefore.textContent = String(step.radiusBefore);
    stepRadiusAfter.textContent = String(step.radiusAfter);
    stepExpansions.textContent = String(step.expansions);
    stepReused.textContent = step.reusedMirror ? "yes" : "no";
    stepLrBefore.textContent = `[${step.leftBefore}, ${step.rightBefore}]`;
    stepLrAfter.textContent = `[${step.leftAfter}, ${step.rightAfter}]`;
    stepExtended.textContent = step.rightBoundaryExtended ? "yes" : "no";
    stepFinalLps.textContent =
      analysisState.longestPalindrome === ""
        ? "(empty)"
        : analysisState.longestPalindrome;
    stepExplored.textContent = exploredSubstring(input, step);
    stepExplanation.textContent = buildExplanation(step);

    applyWalkthroughHighlights(step);
    updatePlayerControls();
  }

  function initWalkthrough(data) {
    stopPlayback();
    analysisState = data;
    steps = Array.isArray(data.steps) ? data.steps.slice() : [];
    stepIndex = 0;

    if (steps.length === 0) {
      walkthroughPanel.hidden = true;
      clearStepFields();
      clearWalkthroughHighlights();
      return;
    }

    walkthroughPanel.hidden = false;
    showStep(0);
  }

  function goPrev() {
    stopPlayback();
    if (stepIndex > 0) {
      showStep(stepIndex - 1);
    }
  }

  /**
   * Advance one step. Returns true if another advance is still possible.
   * When moving onto the final step, the final event is shown and playback stops.
   */
  function goNext() {
    if (steps.length === 0) {
      stopPlayback();
      return false;
    }

    if (stepIndex >= steps.length - 1) {
      // Already on the final recorded event.
      stopPlayback();
      return false;
    }

    showStep(stepIndex + 1);

    if (stepIndex >= steps.length - 1) {
      // Final step is now visible; end playback without an unreachable follow-up tick.
      stopPlayback();
      return false;
    }

    return true;
  }

  function togglePlay() {
    if (steps.length === 0) {
      return;
    }

    // Pause if already playing.
    if (playTimer !== null) {
      stopPlayback();
      return;
    }

    // Always clear any prior timer before starting a new interval.
    stopPlayback();

    if (stepIndex >= steps.length - 1) {
      showStep(0);
    }

    stepPlay.textContent = "Pause";
    stepPlay.setAttribute("aria-label", "Pause walkthrough");
    stepPlay.setAttribute("aria-pressed", "true");

    playTimer = setInterval(() => {
      goNext();
    }, PLAYBACK_MS);
  }

  function resetWalkthrough() {
    stopPlayback();
    if (steps.length > 0) {
      showStep(0);
    }
  }

  function renderResults(data) {
    const input = data.input;
    const lps = data.longestPalindrome;
    const startIndex = data.startIndex;
    const length = data.length;
    const oddRadii = data.oddRadii;
    const evenRadii = data.evenRadii;
    const complexity = data.complexity || {};

    resultLps.textContent = lps === "" ? "(empty)" : lps;
    resultStart.textContent = String(startIndex);
    resultLength.textContent = String(length);
    resultInput.textContent = input === "" ? "(empty)" : input;

    renderCharacterStrip(input, startIndex, length);
    renderOddRadii(oddRadii, startIndex, length);
    renderEvenRadii(evenRadii);

    complexityTime.textContent = complexity.time || "O(n)";
    complexitySpace.textContent = complexity.space || "O(n)";
    complexityN.textContent = String(
      typeof complexity.n === "number" ? complexity.n : input.length
    );

    resultsPanel.hidden = false;
    charPanel.hidden = false;
    oddPanel.hidden = false;
    evenPanel.hidden = false;
    complexityPanel.hidden = false;

    if (Array.isArray(data.steps)) {
      initWalkthrough(data);
    } else {
      resetWalkthroughState();
    }
  }

  function isValidPayload(data) {
    return (
      data &&
      typeof data === "object" &&
      typeof data.input === "string" &&
      typeof data.longestPalindrome === "string" &&
      typeof data.startIndex === "number" &&
      typeof data.length === "number" &&
      Array.isArray(data.oddRadii) &&
      Array.isArray(data.evenRadii)
    );
  }

  /**
   * POST /analyze → bridge → build/analyze_json (C++ Manacher).
   * Body: { "text": "...", "trace": true|false } when walkthrough is enabled.
   */
  async function analyze() {
    const text = inputEl.value;
    const wantTrace = Boolean(traceToggle.checked);
    const requestId = ++latestRequestId;

    if (activeController) {
      activeController.abort();
    }
    activeController = new AbortController();

    // New analysis invalidates any previous walkthrough immediately.
    stopPlayback();
    resetWalkthroughState();

    setLoading(true);
    setStatus(
      wantTrace
        ? "Running C++ Manacher analysis with execution trace…"
        : "Running C++ Manacher analysis…",
      "loading"
    );

    try {
      const body = { text };
      if (wantTrace) {
        body.trace = true;
      }

      const response = await fetch(ANALYZE_URL, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(body),
        signal: activeController.signal,
      });

      let payload = null;
      try {
        payload = await response.json();
      } catch (_err) {
        if (requestId !== latestRequestId) {
          return;
        }
        hideAnalysisPanels();
        setStatus("Received a malformed response from the bridge.", "error");
        return;
      }

      if (requestId !== latestRequestId) {
        return;
      }

      if (!response.ok) {
        hideAnalysisPanels();
        const message =
          payload && typeof payload.error === "string"
            ? payload.error
            : `Request failed (${response.status}).`;
        setStatus(message, "error");
        return;
      }

      if (!isValidPayload(payload)) {
        hideAnalysisPanels();
        setStatus("Response JSON is missing required Manacher fields.", "error");
        return;
      }

      if (wantTrace && !Array.isArray(payload.steps)) {
        hideAnalysisPanels();
        setStatus("Walkthrough was requested but no C++ steps were returned.", "error");
        return;
      }

      renderResults(payload);
      const n = payload.complexity && payload.complexity.n;
      const stepNote =
        Array.isArray(payload.steps) && payload.steps.length > 0
          ? ` · ${payload.steps.length} trace steps`
          : "";
      setStatus(
        `Analysis complete · n = ${typeof n === "number" ? n : payload.input.length}${stepNote}`,
        "ok"
      );
    } catch (err) {
      if (err && err.name === "AbortError") {
        return;
      }
      if (requestId !== latestRequestId) {
        return;
      }
      hideAnalysisPanels();
      setStatus(
        "Could not reach the local bridge. Is python3 bridge/server.py running?",
        "error"
      );
    } finally {
      if (requestId === latestRequestId) {
        setLoading(false);
        activeController = null;
      }
    }
  }

  function clearAll() {
    if (activeController) {
      activeController.abort();
      activeController = null;
    }
    latestRequestId += 1;
    inputEl.value = "";
    updateCharCount();
    hideAnalysisPanels();
    setStatus("");
    setLoading(false);
    inputEl.focus();
  }

  function loadExample(value) {
    inputEl.value = value;
    updateCharCount();
    setStatus("");
    inputEl.focus();
  }

  // ----- Event bindings -----

  inputEl.addEventListener("input", updateCharCount);

  inputEl.addEventListener("keydown", (event) => {
    if ((event.metaKey || event.ctrlKey) && event.key === "Enter") {
      event.preventDefault();
      analyze();
    }
  });

  analyzeBtn.addEventListener("click", () => {
    analyze();
  });

  clearBtn.addEventListener("click", () => {
    clearAll();
  });

  document.querySelectorAll("[data-example]").forEach((button) => {
    button.addEventListener("click", () => {
      loadExample(button.getAttribute("data-example") || "");
    });
  });

  stepPrev.addEventListener("click", () => {
    goPrev();
  });

  stepNext.addEventListener("click", () => {
    stopPlayback();
    goNext();
  });

  stepPlay.addEventListener("click", () => {
    togglePlay();
  });

  stepReset.addEventListener("click", () => {
    resetWalkthrough();
  });

  walkthroughPanel.addEventListener("keydown", (event) => {
    if (walkthroughPanel.hidden) {
      return;
    }
    if (event.key === "ArrowLeft") {
      event.preventDefault();
      goPrev();
    } else if (event.key === "ArrowRight") {
      event.preventDefault();
      stopPlayback();
      goNext();
    } else if (event.key === " ") {
      // Space toggles play when focus is inside the panel (not in inputs).
      if (event.target === inputEl) {
        return;
      }
      event.preventDefault();
      togglePlay();
    }
  });

  // Make the panel focusable for keyboard shortcuts.
  walkthroughPanel.tabIndex = 0;

  updateCharCount();
  hideAnalysisPanels();
})();
