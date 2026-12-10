// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// The toolbar popup: shows the current site and opens the ImageKey page in a tab.
// (The browser's USB chooser can't open from inside a popup.)

let site = "";

chrome.tabs.query({ active: true, currentWindow: true }, ([tab]) => {
  try {
    // Most sites use their name without "www." as the name the key shows.
    site = new URL(tab.url).hostname.replace(/^www\./, "");
  } catch { /* not a web page */ }
  document.getElementById("site").textContent = site || "(not a website)";
  document.getElementById("open").disabled = !site;
});

function openPage(query) {
  chrome.tabs.create({ url: chrome.runtime.getURL("page.html" + query) });
  window.close();
}

document.getElementById("open").onclick = () => openPage("?site=" + encodeURIComponent(site));
document.getElementById("manage").onclick = () => openPage("");
