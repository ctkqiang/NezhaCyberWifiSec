import { ESPLoader, Transport } from "./vendor/esptool-js-0.8.0.js";

const githubRepository = "ctkqiang/NezhaCyberWifiSec";
const gitlabProjectPath = "ctkqiang/nezhacyberwifisec";
const gitlabProjectEncoded = encodeURIComponent(gitlabProjectPath);
const gitlabProjectUrl = `https://gitlab.com/${gitlabProjectPath}`;
const githubReleasesUrl = `https://github.com/${githubRepository}/releases`;
const gitlabReleasesUrl = `${gitlabProjectUrl}/-/releases`;
const githubReleasesApi = `https://api.github.com/repos/${githubRepository}/releases?per_page=100`;
const gitlabApiBase = `https://gitlab.com/api/v4/projects/${gitlabProjectEncoded}`;
const gitlabReleasesApi = `${gitlabApiBase}/releases?per_page=100`;
const githubPagesMirrorBase = "https://www.ctkqiang.xin/NezhaCyberWifiSec/firmware";
const semanticVersionPattern = /^v\d+\.\d+\.\d+$/;
const flashParameters = {
  address: 0x0,
  flashMode: "keep",
  flashFreq: "keep",
  flashSize: "keep",
  baudrate: 460800,
};

const imageChipNames = new Map([
  [0, "ESP32"],
  [2, "ESP32-S2"],
  [5, "ESP32-C3"],
  [9, "ESP32-S3"],
  [12, "ESP32-C2"],
  [13, "ESP32-C6"],
  [16, "ESP32-H2"],
  [18, "ESP32-P4"],
  [20, "ESP32-C61"],
  [23, "ESP32-C5"],
  [25, "ESP32-H21"],
  [28, "ESP32-H4"],
  [31, "ESP32-E22"],
  [32, "ESP32-S31"],
]);

const state = {
  source: "github",
  releases: [],
  selectedRelease: null,
  requestSequence: 0,
  firmware: null,
  transport: null,
  loader: null,
  port: null,
  connected: false,
  chipFamily: null,
  busy: false,
  terminalPartial: "",
  flashProgressLog: -1,
  compatibilityKey: "",
};

const elements = {
  browserSupport: document.getElementById("browserSupport"),
  sourceButtons: Array.from(document.querySelectorAll("[data-source]")),
  versionSelect: document.getElementById("versionSelect"),
  reloadReleases: document.getElementById("reloadReleases"),
  releaseNote: document.getElementById("releaseNote"),
  releaseLink: document.getElementById("releaseLink"),
  firmwareName: document.getElementById("firmwareName"),
  firmwareSize: document.getElementById("firmwareSize"),
  downloadButton: document.getElementById("downloadButton"),
  downloadProgress: document.getElementById("downloadProgress"),
  downloadProgressText: document.getElementById("downloadProgressText"),
  downloadProgressPercent: document.getElementById("downloadProgressPercent"),
  downloadProgressBar: document.getElementById("downloadProgressBar"),
  firmwareHash: document.getElementById("firmwareHash"),
  firmwareTarget: document.getElementById("firmwareTarget"),
  localFirmware: document.getElementById("localFirmware"),
  serialDot: document.getElementById("serialDot"),
  serialTitle: document.getElementById("serialTitle"),
  serialDetail: document.getElementById("serialDetail"),
  connectButton: document.getElementById("connectButton"),
  eraseAll: document.getElementById("eraseAll"),
  allowMismatch: document.getElementById("allowMismatch"),
  compatibilityNote: document.getElementById("compatibilityNote"),
  flashButton: document.getElementById("flashButton"),
  flashProgress: document.getElementById("flashProgress"),
  flashProgressText: document.getElementById("flashProgressText"),
  flashProgressPercent: document.getElementById("flashProgressPercent"),
  flashProgressBar: document.getElementById("flashProgressBar"),
  terminal: document.getElementById("terminal"),
  terminalStatus: document.getElementById("terminalStatus"),
  clearTerminal: document.getElementById("clearTerminal"),
};

const webSerialSupported = "serial" in navigator && window.isSecureContext;

function nowLabel() {
  return new Date().toLocaleTimeString("zh-CN", { hour12: false });
}

function appendTerminalLine(text, tone = "normal", withTime = true) {
  const line = document.createElement("div");
  line.className = "term-line";
  if (tone && tone !== "normal") {
    line.classList.add(`is-${tone}`);
  }
  if (text === "") {
    line.classList.add("term-blank");
  } else {
    if (withTime) {
      const time = document.createElement("span");
      time.className = "term-time";
      time.textContent = nowLabel();
      line.appendChild(time);
    }
    const content = document.createElement("span");
    content.textContent = text;
    line.appendChild(content);
  }
  elements.terminal.appendChild(line);
  while (elements.terminal.childElementCount > 1800) {
    elements.terminal.firstElementChild.remove();
  }
  elements.terminal.scrollTop = elements.terminal.scrollHeight;
}

function stripAnsi(text) {
  return text
    .replace(/\x1b\][^\x07]*(?:\x07|\x1b\\)/g, "")
    .replace(/\x1b\[[0-?]*[ -/]*[@-~]/g, "")
    .replace(/\x1b[@-Z\\-_]/g, "");
}

function appendLoaderText(data) {
  state.terminalPartial += stripAnsi(String(data)).replace(/\r/g, "\n");
  const lines = state.terminalPartial.split("\n");
  state.terminalPartial = lines.pop() ?? "";
  for (const line of lines) {
    appendTerminalLine(line, "normal", false);
  }
  if (state.terminalPartial.length > 1600) {
    appendTerminalLine(state.terminalPartial, "normal", false);
    state.terminalPartial = "";
  }
}

function flushLoaderText() {
  if (state.terminalPartial !== "") {
    appendTerminalLine(state.terminalPartial, "normal", false);
    state.terminalPartial = "";
  }
}

function log(message, tone = "normal") {
  appendTerminalLine(message, tone, true);
}

function setTerminalStatus(text) {
  elements.terminalStatus.textContent = text;
}

function setProgress(kind, visible, percent = 0, label = "") {
  const isDownload = kind === "download";
  const container = isDownload ? elements.downloadProgress : elements.flashProgress;
  const bar = isDownload ? elements.downloadProgressBar : elements.flashProgressBar;
  const percentLabel = isDownload ? elements.downloadProgressPercent : elements.flashProgressPercent;
  const textLabel = isDownload ? elements.downloadProgressText : elements.flashProgressText;
  container.hidden = !visible;
  if (!visible) {
    return;
  }
  const normalized = Number.isFinite(percent) ? Math.max(0, Math.min(100, percent)) : 0;
  bar.style.width = `${normalized}%`;
  percentLabel.textContent = `${Math.round(normalized)}%`;
  if (label) {
    textLabel.textContent = label;
  }
}

function formatBytes(bytes) {
  if (!Number.isFinite(bytes) || bytes < 0) {
    return "—";
  }
  if (bytes < 1024) {
    return `${bytes} B`;
  }
  if (bytes < 1024 * 1024) {
    return `${(bytes / 1024).toFixed(1)} KB`;
  }
  return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
}

function parseDigest(value) {
  if (typeof value !== "string") {
    return null;
  }
  const match = /^sha256:([a-f0-9]{64})$/i.exec(value.trim());
  return match ? match[1].toLowerCase() : null;
}

function filenameFromUrl(urlString) {
  try {
    const url = new URL(urlString);
    const last = url.pathname.split("/").filter(Boolean).pop();
    return last ? decodeURIComponent(last) : null;
  } catch (error) {
    return null;
  }
}

function parseChecksumFile(text, filename) {
  const lines = String(text).split(/\r?\n/);
  for (const line of lines) {
    const match = /^([a-f0-9]{64})\s+\*?(.+)$/i.exec(line.trim());
    if (match && match[2].trim() === filename) {
      return match[1].toLowerCase();
    }
  }
  return null;
}

async function sha256Hex(data) {
  const digest = await crypto.subtle.digest("SHA-256", data);
  return Array.from(new Uint8Array(digest))
    .map((byte) => byte.toString(16).padStart(2, "0"))
    .join("");
}

function hasEspPartitionTable(data) {
  return data instanceof Uint8Array &&
    data.length > 0x8032 &&
    data[0x8000] === 0xaa &&
    data[0x8001] === 0x50;
}

function analyzeEspImage(data) {
  if (!(data instanceof Uint8Array) || data.length < 24) {
    return { valid: false, error: "文件太小，不是 ESP 固件镜像" };
  }
  const partitionTable = hasEspPartitionTable(data);
  let magicOffset = data[0] === 0xe9 ? 0 : -1;
  if (magicOffset < 0 && partitionTable) {
    for (const offset of [0x1000, 0x2000, 0x8000]) {
      if (data.length > offset + 24 && data[offset] === 0xe9) {
        magicOffset = offset;
        break;
      }
    }
  }
  if (magicOffset < 0 && !partitionTable) {
    return { valid: false, error: "不是 ESP 固件镜像（缺少 0xE9 镜像头或 ESP 分区表）" };
  }
  const chipId = magicOffset >= 0
    ? (data[magicOffset + 12] | (data[magicOffset + 13] << 8))
    : 0;
  const target = partitionTable && magicOffset >= 0 ? (imageChipNames.get(chipId) || null) : null;
  if (magicOffset === 0 && !partitionTable && imageChipNames.has(chipId)) {
    return { valid: false, error: "检测到单独的应用镜像；请选择 full-flash.bin 完整刷写镜像" };
  }
  return { valid: true, target, hasPartitionTable: partitionTable };
}

function chipFamilyFromDescription(description) {
  const text = String(description || "").toUpperCase();
  if (/ESP8266|ESP8285/.test(text)) {
    return "ESP8266";
  }
  const names = Array.from(new Set(imageChipNames.values()))
    .sort((left, right) => right.length - left.length);
  for (const name of names) {
    if (text.includes(name.toUpperCase())) {
      return name;
    }
  }
  return null;
}

function firmwareMismatch() {
  return Boolean(
    state.firmware?.target &&
    state.chipFamily &&
    state.firmware.target !== state.chipFamily
  );
}

function compatibilityBlocked() {
  return firmwareMismatch() && !elements.allowMismatch.checked;
}

function updateFirmwareTargetUi(target) {
  elements.firmwareTarget.hidden = false;
  elements.firmwareTarget.textContent = target
    ? `目标芯片：${target}`
    : "目标芯片：未识别（按通用 ESP full-flash 处理）";
}

function syncCompatibilityUi() {
  const mismatch = firmwareMismatch();
  elements.compatibilityNote.hidden = !mismatch;
  if (!mismatch) {
    state.compatibilityKey = "";
    return;
  }
  const target = state.firmware.target;
  const family = state.chipFamily;
  const overridden = elements.allowMismatch.checked;
  elements.compatibilityNote.classList.toggle("is-warning", overridden);
  elements.compatibilityNote.textContent = overridden
    ? `已允许写入不匹配镜像：${target} 固件 → ${family} 芯片。设备可能无法启动。`
    : `当前固件目标为 ${target}，检测到 ${family}。请选择适配 ${family} 的本地 full-flash 镜像，或在“高级选项”中明确允许强制继续。`;
  const key = `${target}:${family}:${overridden}`;
  if (state.compatibilityKey !== key) {
    state.compatibilityKey = key;
    if (overridden) {
      log(`已允许不匹配写入：${target} 固件 → ${family} 芯片；写入成功也不保证能够启动。`, "error");
    } else {
      log(`芯片不匹配：固件目标 ${target}，当前 ${family}。该固件不能用于 ${family}。`, "error");
      log(`请选择适配 ${family} 的本地 full-flash 镜像，或在“高级选项”中明确允许强制继续。`, "muted");
    }
  }
}

async function readResponseBytes(response, onProgress) {
  const total = Number(response.headers.get("content-length")) || 0;
  if (!response.body) {
    const buffer = new Uint8Array(await response.arrayBuffer());
    onProgress(buffer.length, total || buffer.length);
    return buffer;
  }
  const reader = response.body.getReader();
  const chunks = [];
  let received = 0;
  while (true) {
    const { done, value } = await reader.read();
    if (done) {
      break;
    }
    if (value) {
      chunks.push(value);
      received += value.length;
      onProgress(received, total);
    }
  }
  const output = new Uint8Array(received);
  let offset = 0;
  for (const chunk of chunks) {
    output.set(chunk, offset);
    offset += chunk.length;
  }
  return output;
}

function gitlabArtifactUrl(tag, filename, jobName) {
  return `${gitlabApiBase}/jobs/artifacts/${encodeURIComponent(tag)}/raw/dist/${encodeURIComponent(filename)}?job=${encodeURIComponent(jobName)}`;
}

function sameOriginMirrorUrl(tag, filename) {
  return new URL(`firmware/${tag}/${filename}`, document.baseURI).href;
}

function uniqueCandidates(candidates) {
  const seen = new Set();
  return candidates.filter((candidate) => {
    if (!candidate || !candidate.url || seen.has(candidate.url)) {
      return false;
    }
    seen.add(candidate.url);
    return true;
  });
}

function manifestReleaseToGitHubRelease(entry) {
  const tag = String(entry.tag || "");
  const filename = String(entry.filename || "");
  if (!tag || !filename || !semanticVersionPattern.test(tag)) {
    return null;
  }
  const sha256 = /^[a-f0-9]{64}$/i.test(entry.sha256 || "") ? entry.sha256.toLowerCase() : null;
  return {
    source: "github",
    tag,
    name: entry.name || tag,
    publishedAt: entry.publishedAt || "",
    htmlUrl: entry.htmlUrl || `${githubReleasesUrl}/tag/${encodeURIComponent(tag)}`,
    fullFlash: {
      name: filename,
      browser_download_url: `https://github.com/${githubRepository}/releases/download/${tag}/${filename}`,
      digest: sha256 ? `sha256:${sha256}` : null,
    },
    checksumAsset: null,
    checksumName: entry.checksumFilename || `NezhaCyberWifiSec-${tag}-sha256sums.txt`,
    digest: sha256,
  };
}

async function fetchGitHubManifestReleases() {
  const manifestUrls = uniqueCandidates([
    { url: new URL("firmware/releases.json", document.baseURI).href },
    { url: `${githubPagesMirrorBase}/releases.json` },
  ]);
  for (const candidate of manifestUrls) {
    try {
      const response = await fetch(candidate.url, { cache: "no-store" });
      if (!response.ok) {
        continue;
      }
      const payload = await response.json();
      const entries = Array.isArray(payload?.releases) ? payload.releases : [];
      const releases = entries
        .map((entry) => manifestReleaseToGitHubRelease(entry))
        .filter((release) => release && release.tag && release.fullFlash);
      if (releases.length > 0) {
        log(`已读取 GitHub Release 清单：${releases.length} 个版本`, "muted");
        return releases;
      }
    } catch (error) {
      log(`GitHub Release 清单不可用：${candidate.url}`, "muted");
    }
  }
  return [];
}

async function fetchGitHubReleases() {
  const manifestReleases = await fetchGitHubManifestReleases();
  if (manifestReleases.length > 0) {
    return manifestReleases;
  }
  const response = await fetch(githubReleasesApi, {
    headers: { Accept: "application/vnd.github+json" },
    cache: "no-store",
  });
  if (!response.ok) {
    throw new Error(`GitHub API ${response.status}，可能是频率限制或仓库不可用`);
  }
  const payload = await response.json();
  if (!Array.isArray(payload)) {
    throw new Error("GitHub API 返回了意外的数据");
  }
  const mapped = payload
    .filter((release) => release && !release.draft)
    .map((release) => {
      const tag = String(release.tag_name || "");
      const assets = Array.isArray(release.assets) ? release.assets : [];
      const fullFlash = assets.find((asset) => /full-flash\.bin$/i.test(asset.name || ""));
      const checksumAsset = assets.find((asset) => /sha256sums\.txt$/i.test(asset.name || ""));
      return {
        source: "github",
        tag,
        name: release.name || tag,
        publishedAt: release.published_at || release.created_at || "",
        htmlUrl: release.html_url || `${githubReleasesUrl}/tag/${encodeURIComponent(tag)}`,
        fullFlash,
        checksumAsset,
        checksumName: checksumAsset?.name || `NezhaCyberWifiSec-${tag}-sha256sums.txt`,
        digest: parseDigest(fullFlash?.digest),
      };
    })
    .filter((release) => semanticVersionPattern.test(release.tag) && release.fullFlash);
  return mapped.sort((left, right) => new Date(right.publishedAt).getTime() - new Date(left.publishedAt).getTime());
}

async function fetchGitLabReleases() {
  const response = await fetch(gitlabReleasesApi, {
    headers: { Accept: "application/json" },
    cache: "no-store",
  });
  if (!response.ok) {
    throw new Error(`GitLab API ${response.status}，仓库可能未公开或尚未启用 Releases`);
  }
  const payload = await response.json();
  if (!Array.isArray(payload)) {
    throw new Error("GitLab API 返回了意外的数据");
  }
  const mapped = payload
    .map((release) => {
      const tag = String(release.tag_name || "");
      const links = Array.isArray(release.assets?.links) ? release.assets.links : [];
      const fullFlashLink = links.find((link) => /full-flash\.bin/i.test(`${link.name || ""} ${link.url || ""}`));
      const checksumLink = links.find((link) => /sha256sums\.txt/i.test(`${link.name || ""} ${link.url || ""}`));
      return {
        source: "gitlab",
        tag,
        name: release.name || tag,
        publishedAt: release.released_at || release.created_at || "",
        htmlUrl: `${gitlabProjectUrl}/-/releases/${encodeURIComponent(tag)}`,
        fullFlashLink,
        fullFlashName: filenameFromUrl(fullFlashLink?.url) || `NezhaCyberWifiSec-${tag}-full-flash.bin`,
        checksumName: filenameFromUrl(checksumLink?.url) || `NezhaCyberWifiSec-${tag}-sha256sums.txt`,
        digest: null,
      };
    })
    .filter((release) => semanticVersionPattern.test(release.tag) && release.fullFlashLink);
  return mapped.sort((left, right) => new Date(right.publishedAt).getTime() - new Date(left.publishedAt).getTime());
}

function releaseDisplayLabel(release) {
  return release.tag;
}

function setReleaseLink(url, label) {
  elements.releaseLink.hidden = false;
  elements.releaseLink.href = url;
  elements.releaseLink.textContent = label;
}

function clearFirmware(note = "尚未选择固件") {
  state.firmware = null;
  state.compatibilityKey = "";
  elements.firmwareName.textContent = note;
  elements.firmwareSize.textContent = "—";
  elements.firmwareHash.hidden = true;
  elements.firmwareHash.textContent = "";
  elements.firmwareTarget.hidden = true;
  elements.firmwareTarget.textContent = "";
  elements.downloadProgress.hidden = true;
  elements.downloadProgressBar.style.width = "0%";
  elements.flashProgress.hidden = true;
  elements.flashProgressBar.style.width = "0%";
  refreshControls();
}

function updateSelectedRelease(announce) {
  const release = state.releases.find((item) => item.tag === elements.versionSelect.value) || null;
  state.selectedRelease = release;
  if (!release) {
    elements.releaseNote.textContent = "请选择一个发布版本。";
    elements.releaseLink.hidden = true;
    clearFirmware();
    return;
  }
  elements.releaseLink.hidden = false;
  elements.releaseLink.href = release.htmlUrl;
  elements.releaseLink.textContent = "Release 页面 ↗";
  elements.releaseNote.textContent = `${release.name} · ${release.source === "github" ? "GitHub Release" : "GitLab Release"}`;
  clearFirmware(`待获取 ${release.tag} 完整固件`);
  if (announce) {
    log(`已选择 ${release.source === "github" ? "GitHub" : "GitLab"} Release：${release.tag}`, "accent");
  }
}

function refreshControls() {
  const hasRelease = Boolean(state.selectedRelease);
  const blocked = compatibilityBlocked();
  elements.downloadButton.disabled = state.busy || !hasRelease;
  elements.versionSelect.disabled = state.busy || state.releases.length === 0;
  elements.reloadReleases.disabled = state.busy;
  elements.localFirmware.disabled = state.busy;
  elements.eraseAll.disabled = state.busy;
  elements.allowMismatch.disabled = state.busy;
  elements.sourceButtons.forEach((button) => {
    button.disabled = state.busy;
  });
  elements.connectButton.disabled = state.busy || !webSerialSupported;
  elements.connectButton.textContent = state.connected ? "断开串口" : "连接 ESP 芯片";
  elements.flashButton.disabled = state.busy || !state.firmware || !state.connected || blocked;
  elements.flashButton.textContent = blocked ? "芯片不匹配" : state.busy && state.loader && state.connected ? "写入中…" : "写入固件";
  if (state.busy) {
    elements.downloadButton.disabled = true;
  }
  syncCompatibilityUi();
}

function updateSerialState(title, detail, mode = "idle") {
  elements.serialTitle.textContent = title;
  elements.serialDetail.textContent = detail;
  const status = elements.serialDot.parentElement;
  status.classList.toggle("is-connected", mode === "connected");
  status.classList.toggle("is-busy", mode === "busy");
}

async function loadReleases() {
  const requestId = ++state.requestSequence;
  const sourceLabel = state.source === "github" ? "GitHub Release" : "GitLab Release";
  const sourceReleasesUrl = state.source === "github" ? githubReleasesUrl : gitlabReleasesUrl;
  elements.versionSelect.disabled = true;
  elements.reloadReleases.disabled = true;
  elements.versionSelect.replaceChildren(new Option("正在读取 Releases…", ""));
  elements.releaseNote.textContent = "正在读取发布版本…";
  elements.releaseLink.hidden = true;
  state.releases = [];
  state.selectedRelease = null;
  clearFirmware("加载 Releases 后选择版本");
  setTerminalStatus("读取 Releases");
  log(`正在读取 ${sourceLabel} 列表…`, "muted");
  try {
    const releases = state.source === "github" ? await fetchGitHubReleases() : await fetchGitLabReleases();
    if (requestId !== state.requestSequence) {
      return;
    }
    state.releases = releases;
    elements.versionSelect.replaceChildren();
    if (releases.length === 0) {
      elements.versionSelect.appendChild(new Option("暂无可用版本", ""));
      elements.releaseNote.textContent = `尚未找到带 full-flash 固件的 ${sourceLabel}。`;
      setReleaseLink(sourceReleasesUrl, "查看 Releases 页面 ↗");
      log(`${sourceLabel} 暂无可用版本。请先推送 vX.Y.Z tag 并完成 Release 发布，或使用本地固件。`, "error");
    } else {
      for (const release of releases) {
        elements.versionSelect.appendChild(new Option(releaseDisplayLabel(release), release.tag));
      }
      elements.versionSelect.value = releases[0].tag;
      updateSelectedRelease(false);
      log(`已读取 ${sourceLabel}：${releases.length} 个版本；默认 ${releases[0].tag}`, "success");
    }
    refreshControls();
  } catch (error) {
    if (requestId !== state.requestSequence) {
      return;
    }
    elements.versionSelect.replaceChildren(new Option("读取失败", ""));
    elements.releaseNote.textContent = "读取 Release 列表失败。";
    setReleaseLink(sourceReleasesUrl, "查看 Releases 页面 ↗");
    log(`读取 ${sourceLabel} 失败：${error instanceof Error ? error.message : String(error)}`, "error");
    setTerminalStatus("Release 读取失败");
    refreshControls();
  } finally {
    if (requestId === state.requestSequence) {
      elements.reloadReleases.disabled = false;
    }
  }
}

async function readExpectedChecksum(release) {
  if (release.digest) {
    return release.digest;
  }
  const candidates = [];
  if (release.source === "gitlab") {
    candidates.push({
      url: gitlabArtifactUrl(release.tag, release.checksumName, "checksums"),
      label: "GitLab checksum artifact",
    });
  }
  candidates.push({
    url: sameOriginMirrorUrl(release.tag, release.checksumName),
    label: "同源 checksum 镜像",
  });
  candidates.push({
    url: `${githubPagesMirrorBase}/${release.tag}/${encodeURIComponent(release.checksumName)}`,
    label: "GitHub Pages checksum 镜像",
  });
  for (const candidate of uniqueCandidates(candidates)) {
    try {
      const response = await fetch(candidate.url, { cache: "no-store" });
      if (!response.ok) {
        continue;
      }
      const checksum = parseChecksumFile(await response.text(), release.source === "gitlab" ? release.fullFlashName : release.fullFlash.name);
      if (checksum) {
        log(`已读取校验和：${candidate.label}`, "muted");
        return checksum;
      }
    } catch (error) {
      log(`校验和源不可用：${candidate.label}`, "muted");
    }
  }
  return null;
}

function firmwareDownloadCandidates(release) {
  const filename = release.source === "github" ? release.fullFlash.name : release.fullFlashName;
  const common = [
    { url: sameOriginMirrorUrl(release.tag, filename), label: "同源固件镜像" },
    { url: `${githubPagesMirrorBase}/${release.tag}/${encodeURIComponent(filename)}`, label: "GitHub Pages 固件镜像" },
  ];
  if (release.source === "github") {
    return uniqueCandidates([
      ...common,
      {
        url: gitlabArtifactUrl(release.tag, filename, "build_firmware"),
        label: "GitLab Release 构建产物",
      },
      { url: release.fullFlash.browser_download_url, label: "GitHub Release 资产" },
    ]);
  }
  return uniqueCandidates([
    {
      url: gitlabArtifactUrl(release.tag, filename, "build_firmware"),
      label: "GitLab Release 构建产物",
    },
    ...common,
    { url: release.fullFlashLink.url, label: "GitLab Release 资产链接" },
  ]);
}

async function downloadFirmware() {
  const release = state.selectedRelease;
  if (!release || state.busy) {
    return;
  }
  state.busy = true;
  elements.flashProgress.hidden = true;
  refreshControls();
  setTerminalStatus("下载固件");
  const filename = release.source === "github" ? release.fullFlash.name : release.fullFlashName;
  log(`开始获取 ${filename}（${release.tag}）…`, "accent");
  setProgress("download", true, 0, "正在选择下载源…");
  try {
    const expected = await readExpectedChecksum(release);
    let download = null;
    let lastFailure = null;
    for (const candidate of firmwareDownloadCandidates(release)) {
      try {
        setProgress("download", true, 0, `正在连接 ${candidate.label}…`);
        const response = await fetch(candidate.url, { cache: "no-store" });
        if (!response.ok) {
          lastFailure = `HTTP ${response.status}`;
          log(`${candidate.label} 不可用（HTTP ${response.status}）`, "muted");
          continue;
        }
        const data = await readResponseBytes(response, (received, total) => {
          const percent = total > 0 ? (received / total) * 100 : 0;
          setProgress("download", true, percent, `正在下载 ${formatBytes(received)}${total > 0 ? ` / ${formatBytes(total)}` : ""}`);
        });
        download = { data, label: candidate.label, url: candidate.url };
        break;
      } catch (error) {
        lastFailure = error instanceof Error ? error.message : String(error);
        log(`${candidate.label} 下载失败：${lastFailure}`, "muted");
      }
    }
    if (!download) {
      throw new Error(`未能从发布源取得固件${lastFailure ? `：${lastFailure}` : ""}`);
    }
    setProgress("download", true, 100, `已下载 · ${formatBytes(download.data.length)}`);
    log(`已从 ${download.label} 取得固件：${formatBytes(download.data.length)}`, "success");
    const analysis = analyzeEspImage(download.data);
    if (!analysis.valid) {
      throw new Error(analysis.error);
    }
    const actual = await sha256Hex(download.data);
    if (expected && actual !== expected) {
      throw new Error(`SHA-256 校验失败：期望 ${expected}，实际 ${actual}`);
    }
    if (expected) {
      log(`SHA-256 校验通过：${actual}`, "success");
    } else {
      log(`未找到发布校验和；本地 SHA-256：${actual}`, "accent");
    }
    state.firmware = {
      name: filename,
      size: download.data.length,
      data: download.data,
      sha256: actual,
      expectedSha256: expected || null,
      tag: release.tag,
      source: release.source,
      target: analysis.target,
    };
    elements.firmwareName.textContent = filename;
    elements.firmwareSize.textContent = formatBytes(download.data.length);
    elements.firmwareHash.hidden = false;
    elements.firmwareHash.textContent = expected ? `SHA-256 ✓ ${actual}` : `SHA-256 ${actual}`;
    updateFirmwareTargetUi(analysis.target);
    log(`固件目标：${analysis.target || "未识别（按通用 ESP full-flash 镜像处理）"}`, analysis.target ? "muted" : "accent");
    log(`固件已就绪。下一步：连接 ${analysis.target || "目标 ESP"} USB 串口。`, "success");
    setTerminalStatus("固件已校验");
  } catch (error) {
    clearFirmware("固件获取失败");
    elements.releaseNote.textContent = "下载或校验失败，请查看终端。";
    log(`固件准备失败：${error instanceof Error ? error.message : String(error)}`, "error");
    log("也可以在 Release 页面手动下载 full-flash.bin，再使用本地固件选项安装。", "muted");
    setTerminalStatus("固件失败");
  } finally {
    state.busy = false;
    refreshControls();
  }
}

async function loadLocalFirmware(file) {
  if (!file || state.busy) {
    return;
  }
  state.busy = true;
  refreshControls();
  setTerminalStatus("读取本地固件");
  try {
    if (file.size > 32 * 1024 * 1024) {
      throw new Error("固件文件超过 32MB，无法作为通用 ESP 完整刷写镜像");
    }
    const data = new Uint8Array(await file.arrayBuffer());
    const analysis = analyzeEspImage(data);
    if (!analysis.valid) {
      throw new Error(analysis.error);
    }
    const actual = await sha256Hex(data);
    state.firmware = {
      name: file.name,
      size: data.length,
      data,
      sha256: actual,
      expectedSha256: null,
      tag: "local",
      source: "local",
      target: analysis.target,
    };
    elements.firmwareName.textContent = file.name;
    elements.firmwareSize.textContent = formatBytes(data.length);
    elements.firmwareHash.hidden = false;
    elements.firmwareHash.textContent = `SHA-256 ${actual}`;
    elements.downloadProgress.hidden = true;
    updateFirmwareTargetUi(analysis.target);
    log(`已载入本地固件：${file.name} · ${formatBytes(data.length)}`, "success");
    log(`本地 SHA-256：${actual}`, "muted");
    log(`固件目标：${analysis.target || "未识别（按通用 ESP full-flash 镜像处理）"}`, analysis.target ? "muted" : "accent");
    log(`固件已就绪。下一步：连接 ${analysis.target || "目标 ESP"} USB 串口。`, "success");
    setTerminalStatus("本地固件已就绪");
  } catch (error) {
    clearFirmware("本地固件不可用");
    log(`本地固件读取失败：${error instanceof Error ? error.message : String(error)}`, "error");
    setTerminalStatus("固件失败");
  } finally {
    state.busy = false;
    refreshControls();
  }
}

async function releaseSerial(announce) {
  const transport = state.transport;
  state.transport = null;
  state.loader = null;
  state.port = null;
  state.connected = false;
  state.chipFamily = null;
  state.compatibilityKey = "";
  if (transport) {
    try {
      await transport.disconnect();
    } catch (error) {
      log(`串口释放时提示：${error instanceof Error ? error.message : String(error)}`, "muted");
    }
  }
  updateSerialState("未连接串口", "等待选择 ESP 芯片的 USB 串口", "idle");
  if (announce) {
    log("串口已断开。", "muted");
  }
  setTerminalStatus("空闲");
  refreshControls();
}

async function connectSerial() {
  if (!webSerialSupported) {
    log("当前浏览器不支持 Web Serial。请使用桌面版 Chrome 或 Edge，并通过 HTTPS 打开本页。", "error");
    return;
  }
  if (state.busy) {
    return;
  }
  if (state.connected) {
    state.busy = true;
    refreshControls();
    await releaseSerial(true);
    state.busy = false;
    refreshControls();
    return;
  }
  state.busy = true;
  updateSerialState("正在选择串口…", "请在浏览器弹窗中选择目标 ESP 芯片对应的串口设备", "busy");
  setTerminalStatus("连接串口");
  refreshControls();
  let port = null;
  try {
    port = await navigator.serial.requestPort();
    const info = port.getInfo ? port.getInfo() : {};
    const identifiers = [];
    if (info.usbVendorId !== undefined) {
      identifiers.push(`USB ${info.usbVendorId.toString(16).padStart(4, "0")}:${(info.usbProductId ?? 0).toString(16).padStart(4, "0")}`);
    }
    const portLabel = identifiers.join(" ") || "USB 串口";
    log(`已选择串口：${portLabel}`, "accent");
    updateSerialState("正在同步 ESP 芯片…", `${portLabel} · 等待芯片响应`, "busy");
    state.port = port;
    const transport = new Transport(port, false);
    state.transport = transport;
    const loader = new ESPLoader({
      transport,
      baudrate: flashParameters.baudrate,
      romBaudrate: 115200,
      terminal: {
        clean: () => {},
        writeLine: (data) => appendLoaderText(`${data}\n`),
        write: (data) => appendLoaderText(data),
      },
      debugLogging: false,
    });
    state.loader = loader;
    log("正在连接 ESP ROM bootloader（可在设备上按住 BOOT 后点按 RESET）…", "muted");
    const chip = await loader.main();
    flushLoaderText();
    state.chipFamily = chipFamilyFromDescription(chip);
    state.connected = true;
    updateSerialState(`已连接 ${chip}`, `${portLabel} · 串口已锁定，可以写入固件`, "connected");
    log(`串口连接成功：${chip}${state.chipFamily ? `（${state.chipFamily}）` : ""}`, "success");
    log("已就绪。请先确认固件目标芯片与 SHA-256，再点击“写入固件”。", "success");
    setTerminalStatus("已连接");
  } catch (error) {
    if (error && (error.name === "NotFoundError" || error.name === "AbortError")) {
      log("已取消选择串口。", "muted");
    } else {
      log(`串口连接失败：${error instanceof Error ? error.message : String(error)}`, "error");
      log("请确认使用带数据线的 USB 线，关闭其他串口工具，并按住 BOOT 后点按 RESET 重试。", "muted");
    }
    await releaseSerial(false);
    setTerminalStatus("未连接");
  } finally {
    state.busy = false;
    refreshControls();
  }
}

async function flashFirmware() {
  if (state.busy || !state.firmware || !state.connected || !state.loader || compatibilityBlocked()) {
    return;
  }
  const firmware = state.firmware;
  const loader = state.loader;
  state.busy = true;
  state.flashProgressLog = -1;
  refreshControls();
  setTerminalStatus("写入闪存");
  setProgress("flash", true, 0, "正在准备写入…");
  log(`开始写入 ${state.chipFamily || "ESP"} 闪存：${firmware.name} · ${formatBytes(firmware.size)} · 地址 0x0`, "accent");
  log("Flash 参数：沿用镜像头中的设置（自动适配当前芯片）", "muted");
  if (elements.eraseAll.checked) {
    log("已选择：擦除整片 Flash（恢复出厂设置）。", "accent");
  }
  try {
    await loader.writeFlash({
      fileArray: [{ data: firmware.data, address: flashParameters.address }],
      flashMode: flashParameters.flashMode,
      flashFreq: flashParameters.flashFreq,
      flashSize: flashParameters.flashSize,
      eraseAll: elements.eraseAll.checked,
      compress: true,
      reportProgress: (fileIndex, written, total) => {
        const percent = total > 0 ? (written / total) * 100 : 0;
        setProgress("flash", true, percent, `正在写入 ${formatBytes(written)}${total > 0 ? ` / ${formatBytes(total)}` : ""}`);
        if (percent >= state.flashProgressLog + 10 || (percent >= 100 && state.flashProgressLog < 100)) {
          state.flashProgressLog = Math.floor(percent / 10) * 10;
          log(`写入进度：${Math.round(percent)}%（${formatBytes(written)} / ${formatBytes(total)}）`, "progress");
        }
      },
    });
    setProgress("flash", true, 100, `写入完成 · ${formatBytes(firmware.size)}`);
    log("Flash 写入完成，芯片端 Flash MD5 校验通过。", "success");
    log("正在重启设备…", "muted");
    await loader.after("hard_reset");
    log("设备已重启并释放串口。若刷写的是本项目固件，请等待 NezhaCyber 热点重新出现。", "success");
    await releaseSerial(false);
    setTerminalStatus("安装完成");
    elements.releaseNote.textContent = `已完成 ${firmware.name} 的写入。`;
  } catch (error) {
    log(`写入失败：${error instanceof Error ? error.message : String(error)}`, "error");
    log("请保持 USB 连接，按住 BOOT 后点按 RESET，然后重新连接串口再试。", "muted");
    setProgress("flash", true, 0, "写入失败");
    await releaseSerial(false);
    setTerminalStatus("写入失败");
  } finally {
    state.busy = false;
    refreshControls();
  }
}

function renderLocalFirmwareHint() {
  log("提示：本地固件接受 ESP8266 / ESP32 系列等 ESP full-flash 镜像（写入地址 0x0）。", "muted");
}

function initialize() {
  if (webSerialSupported) {
    elements.browserSupport.classList.add("is-supported");
    elements.browserSupport.lastElementChild.textContent = "桌面版 Chrome / Edge 已支持 Web Serial；连接后可在页面终端查看串口输出。";
  } else {
    elements.browserSupport.classList.add("is-unsupported");
    elements.browserSupport.lastElementChild.textContent = "当前浏览器不支持 Web Serial。请使用桌面版 Chrome 或 Edge，并通过 HTTPS 打开本页；仍可选择本地固件备用。";
  }
  elements.sourceButtons.forEach((button) => {
    button.addEventListener("click", () => {
      if (state.busy || button.dataset.source === state.source) {
        return;
      }
      state.source = button.dataset.source;
      elements.sourceButtons.forEach((item) => {
        const active = item === button;
        item.classList.toggle("is-active", active);
        item.setAttribute("aria-pressed", active ? "true" : "false");
      });
      const label = state.source === "github" ? "GitHub Release" : "GitLab Release";
      log(`切换固件来源：${label}`, "accent");
      loadReleases();
    });
  });
  elements.versionSelect.addEventListener("change", () => {
    if (state.busy) {
      return;
    }
    updateSelectedRelease(true);
    refreshControls();
  });
  elements.reloadReleases.addEventListener("click", () => {
    if (!state.busy) {
      loadReleases();
    }
  });
  elements.downloadButton.addEventListener("click", downloadFirmware);
  elements.connectButton.addEventListener("click", connectSerial);
  elements.flashButton.addEventListener("click", flashFirmware);
  elements.allowMismatch.addEventListener("change", () => {
    state.compatibilityKey = "";
    refreshControls();
  });
  elements.clearTerminal.addEventListener("click", () => {
    elements.terminal.replaceChildren();
    state.terminalPartial = "";
  });
  elements.localFirmware.addEventListener("change", () => {
    const file = elements.localFirmware.files?.[0];
    if (file) {
      renderLocalFirmwareHint();
      loadLocalFirmware(file);
    }
  });
  window.addEventListener("beforeunload", (event) => {
    if (state.busy || state.connected) {
      event.preventDefault();
      event.returnValue = "";
    }
  });
  appendTerminalLine("哪吒网络安全 · USB 串口刷写器已就绪。", "accent");
  if (webSerialSupported) {
    appendTerminalLine("Web Serial 可用；请选择 Release 版本或本地 full-flash 固件。", "muted");
  } else {
    appendTerminalLine("Web Serial 不可用；可下载固件或选择本地 full-flash.bin。", "muted");
  }
  refreshControls();
  loadReleases();
}

initialize();
