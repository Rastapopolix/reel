// SPDX-License-Identifier: GPL-3.0-only
// Day and night for every page of the site (project page, installer, simulator, manual): night, the tape box's deep
// blue, unless the visitor chose day (white, the blue as the ink). Loaded in the head, so the page never flashes the
// other one. The button #theme names the one it turns to; a "themechange" event tells a page that draws (the installer).
(() => {
  const root = document.documentElement, KEY = "reel-theme";
  const day = () => root.classList.contains("day");
  const show = () => {
    const b = document.getElementById("theme"), m = document.querySelector('meta[name="theme-color"]');
    if (b) b.textContent = day() ? "NIGHT" : "DAY";
    if (m) m.content = day() ? "#FFFFFF" : "#16295A";
  };
  try { root.classList.toggle("day", localStorage.getItem(KEY) === "day"); } catch (e) {}
  addEventListener("DOMContentLoaded", () => {
    show();
    const b = document.getElementById("theme");
    if (b) b.addEventListener("click", () => {
      root.classList.toggle("day");
      try { localStorage.setItem(KEY, day() ? "day" : "night"); } catch (e) {}
      show();
      dispatchEvent(new Event("themechange"));
    });
  });
})();
