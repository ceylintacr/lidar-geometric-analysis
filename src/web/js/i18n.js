const TEXT = {
  en: {
    title: "LIDAR Geometric Analysis", plot: "Scan seen from above, robot in the middle", theme: "Switch theme",
    fit: "Fit", zoomIn: "Zoom in", zoomOut: "Zoom out", open: "Open scan", examples: "Example scans", ownFile: "Your file",
    room: "Rectangular room", lShaped: "L-shaped room", missing: "Missing data",
    corners: "Corners, nearest first", walls: "Walls", settings: "Detection settings", reset: "Reset settings",
    tolerance: "Allowed distance from the wall", maxGap: "Largest gap inside a wall",
    minPoints: "Fewest points in a wall", minAngle: "Smallest corner angle",
    noCorners: "No corners with these settings.", noWalls: "No walls with these settings.",
    summary: (valid, all) => `${valid} of ${all} measurements are valid.`,
    points: n => `${n} points`, failed: "This scan could not be read.", tooBig: "This file is larger than 5 MB.",
    noEngine: "The program could not be loaded. Check your connection and reload the page.",
  },
  tr: {
    title: "LIDAR Geometrik Analiz", plot: "Taramanın üstten görünümü, robot ortada", theme: "Temayı değiştir",
    fit: "Sığdır", zoomIn: "Yakınlaştır", zoomOut: "Uzaklaştır", open: "Tarama aç", examples: "Örnek taramalar", ownFile: "Senin dosyan",
    room: "Dikdörtgen oda", lShaped: "L şeklinde oda", missing: "Eksik veri",
    corners: "Köşeler, en yakından uzağa", walls: "Duvarlar", settings: "Algılama ayarları", reset: "Ayarları sıfırla",
    tolerance: "Duvardan izin verilen uzaklık", maxGap: "Duvar içindeki en büyük boşluk",
    minPoints: "Duvardaki en az nokta", minAngle: "En küçük köşe açısı",
    noCorners: "Bu ayarlarla köşe bulunamadı.", noWalls: "Bu ayarlarla duvar bulunamadı.",
    summary: (valid, all) => `${all} ölçümün ${valid} tanesi geçerli.`,
    points: n => `${n} nokta`, failed: "Bu tarama okunamadı.", tooBig: "Bu dosya 5 MB'tan büyük.",
    noEngine: "Program yüklenemedi. Bağlantını kontrol edip sayfayı yenile.",
  },
};

let language = localStorage.getItem("language") || (navigator.language.startsWith("tr") ? "tr" : "en");

export const t = key => TEXT[language][key];

export function applyLanguage(next = language) {
  language = next;
  localStorage.setItem("language", next);
  document.documentElement.lang = next;
  document.title = t("title");
  for (const node of document.querySelectorAll("[data-text]")) node.textContent = t(node.dataset.text);
  for (const node of document.querySelectorAll("[data-label]")) node.ariaLabel = t(node.dataset.label);
  document.getElementById("lang").textContent = next === "en" ? "TR" : "EN";
}

export const otherLanguage = () => (language === "en" ? "tr" : "en");
export const format = (value, digits = 2) =>
  value.toLocaleString(language, { minimumFractionDigits: digits, maximumFractionDigits: digits });
