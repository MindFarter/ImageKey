// SPDX-License-Identifier: AGPL-3.0-only
// SPDX-FileCopyrightText: 2026 MindFarter <https://github.com/MindFarter/ImageKey>
// The ImageKey page: connect the key, pick a site and a photo, send it, manage pictures.
import { ImageKey } from "./imagekey-usb.js";
import { dither, paletteRgb } from "./dither.js";

const $ = (id) => document.getElementById(id);
let key = null;
let indices = null;   // the chosen photo in the key's colours

function say(text) {
  $("status").textContent = text;
}

// Every key action: one at a time, with plain messages.
async function busy(work) {
  document.querySelectorAll("button").forEach((b) => (b.disabled = true));
  try {
    await work();
  } catch (e) {
    say(e.name === "NotFoundError" ? "No key was chosen." : e.message);
  } finally {
    document.querySelectorAll("button").forEach((b) => (b.disabled = false));
    $("send").disabled = !(key && indices);
  }
}

$("site").value = new URLSearchParams(location.search).get("site") || "";

$("connect").onclick = () => busy(async () => {
  if (key) await key.close();
  key = await ImageKey.connect();
  $("preview").width = $("preview").height = key.pictureSize;
  $("picture-step").hidden = false;
  $("list-step").hidden = false;
  say("Your key is connected.");
  await showList();
});

$("file").onchange = async () => {
  const file = $("file").files[0];
  if (!file || !key) return;
  const img = await createImageBitmap(file);
  const n = key.pictureSize;
  // Fill the square: crop the middle of the photo.
  const s = Math.min(img.width, img.height);
  const canvas = new OffscreenCanvas(n, n);
  const ctx = canvas.getContext("2d");
  ctx.drawImage(img, (img.width - s) / 2, (img.height - s) / 2, s, s, 0, 0, n, n);
  indices = dither(ctx.getImageData(0, 0, n, n).data, n, n);

  const out = $("preview").getContext("2d");
  const shown = out.createImageData(n, n);
  indices.forEach((i, p) => {
    const [r, g, b] = paletteRgb(i);
    shown.data.set([r, g, b, 255], p * 4);
  });
  out.putImageData(shown, 0, 0);
  $("send").disabled = false;
};

$("send").onclick = () => busy(async () => {
  const site = $("site").value.trim();
  if (!site) throw new Error("Type the site name first.");
  await key.setPicture(site, indices, (done) => {
    say(done < 1 ? `Sending the picture... ${Math.round(done * 100)}%`
                 : "Look at your key. Press BOOT to say yes (you have 60 seconds).");
  });
  say(`Done. Your key will show this picture for ${site}.`);
  await showList();
});

async function showList() {
  const names = await key.listPictures();
  $("count").textContent = (key.maxPictures === 65535
    ? `${names.length} pictures on the key's memory card.`
    : `${names.length} of ${key.maxPictures} pictures used.`) + " Other sites show their own pattern.";
  const list = $("list");
  list.replaceChildren();
  for (const name of names) {
    const li = document.createElement("li");
    const label = document.createElement("span");
    label.textContent = name;
    const remove = document.createElement("button");
    remove.textContent = "Remove";
    remove.setAttribute("aria-label", `Remove the picture for ${name}`);
    remove.onclick = () => busy(async () => {
      say("Look at your key. Press BOOT to remove the picture (you have 60 seconds).");
      await key.removePicture(name);
      say(`Removed. ${name} will show its own pattern again.`);
      await showList();
    });
    li.append(label, remove);
    list.append(li);
  }
}
