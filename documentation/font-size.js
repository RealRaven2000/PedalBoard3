(() => {
  const controls = document.querySelector(".font-controls");
  const [smaller, larger] = controls.querySelectorAll("button");
  const key = "pedalboard3.help.fontSize";
  const toggle = controls.querySelector("#darkMode");
  const themeKey = "pedalboard3.help.theme";
  let size = 100;

  function applySize(value) {
    size = Math.max(75, Math.min(200, value));
    document.documentElement.style.fontSize = size + "%";
    smaller.disabled = size === 75;
    larger.disabled = size === 200;
  }

  // Local file storage can be isolated per page or disabled by the browser.
  const params = new URLSearchParams(location.search);
  let saved = params.get("textSize");
  let theme = params.get("theme");
  try {
    theme ??= localStorage.getItem(themeKey);
    saved ??= localStorage.getItem(key);
  } catch {
    // Relative links carry the selected size when storage is unavailable.
  }
  applySize(Number(saved) || 100);
  toggle.checked = theme === "dark";

  function applyTheme() {
    document.documentElement.dataset.mode = toggle.checked ? "dark" : "light";
  }

  applyTheme();

  const header = document.querySelector("#header");
  const pages = Array.from(document.querySelectorAll("#index a"));
  const currentPath = location.pathname.replace(/\/$/, "/index.html");
  const current = pages.findIndex(link => link.pathname === currentPath);
  if (current >= 0) {
    pages[current].setAttribute("aria-current", "page");
    const nav = document.createElement("nav");
    nav.setAttribute("aria-label", "Help pages");
    for (const [step, label] of [[-1, "Previous"], [1, "Next"]]) {
      const page = pages[current + step];
      const button = document.createElement(page ? "a" : "span");
      const svg = document.createElementNS("http://www.w3.org/2000/svg", "svg");
      svg.setAttribute("viewBox", "0 0 24 24");
      svg.setAttribute("aria-hidden", "true");
      const arrow = document.createElementNS(svg.namespaceURI, "path");
      arrow.setAttribute("d", "M2 9h10V3l10 9-10 9v-6H2z");
      if (step < 0) arrow.setAttribute("transform", "rotate(180 12 12)");
      svg.append(arrow);
      button.append(svg);
      if (page) {
        button.href = page.href;
        button.title = label + " page: " + page.textContent.replace(/^- /, "");
        button.setAttribute("aria-label", button.title);
      } else {
        button.setAttribute("aria-disabled", "true");
      }
      nav.append(button);
    }
    header.append(nav);
  }
  header.append(controls);

  function updateLinks() {
    for (const link of document.querySelectorAll('a[href*=".html"]')) {
      const url = new URL(link.href);
      if (url.protocol === location.protocol && url.host === location.host) {
        url.searchParams.set("textSize", size);
        url.searchParams.set("theme", document.documentElement.dataset.mode);
        link.href = url.href;
      }
    }
  }

  function adjust(step) {
    applySize(size + step);
    try {
      localStorage.setItem(key, String(size));
    } catch {
      // The current page and its links still work offline.
    }
    updateLinks();
  }

  smaller.addEventListener("click", () => adjust(-5));
  larger.addEventListener("click", () => adjust(5));
  toggle.addEventListener("change", () => {
    applyTheme();
    try {
      localStorage.setItem(themeKey, document.documentElement.dataset.mode);
    } catch {
      // Links also preserve the theme across local files.
    }
    updateLinks();
  });
  if (saved || theme) {
    updateLinks();
  }
  controls.hidden = false;

  function compactHeader() {
    header.classList.toggle("compact", window.scrollY > 24);
  }
  compactHeader();
  window.addEventListener("scroll", compactHeader, { passive: true });
  new ResizeObserver(() => {
    document.documentElement.style.setProperty(
      "--help-offset", header.offsetHeight + "px"
    );
    const active = document.querySelector('#index a[aria-current="page"]');
    const menu = document.querySelector("#index");
    if (active && menu.scrollHeight > menu.clientHeight) {
      menu.scrollTop = active.offsetTop - (menu.clientHeight - active.offsetHeight) / 2;
    }
  }).observe(header);
})();
