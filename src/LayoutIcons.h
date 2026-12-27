#pragma once

namespace LayoutIcons
{
  constexpr int firstId = 73100;
  constexpr const char* names[] = {
    "Align Left", "Align Horizontal Centre", "Align Right",
    "Align Top", "Align Vertical Centre", "Align Bottom",
    "Equal Horizontal Gaps", "Equal Vertical Gaps",
    "Undo", "Redo", "Sound steps", "All steps"
  };
  // Embed the approved SVGs so the executable needs no external icon directory.
  constexpr const char* svg[] = {
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g>
    <rect x="2" y="2" width="2" height="20"/><rect fill="white" x="4" y="4" width="16" height="4"/><rect fill="white" x="4" y="10" width="9" height="4"/><rect fill="white" x="4" y="16" width="13" height="4"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g>
    <rect x="11" y="2" width="2" height="20"/><rect fill="white" x="4" y="4" width="16" height="4"/><rect fill="white" x="7.5" y="10" width="9" height="4"/><rect fill="white" x="5.5" y="16" width="13" height="4"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g>
    <rect x="20" y="2" width="2" height="20"/><rect fill="white" x="4" y="4" width="16" height="4"/><rect fill="white" x="11" y="10" width="9" height="4"/><rect fill="white" x="7" y="16" width="13" height="4"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g transform="matrix(0 1 1 0 0 0)">
    <rect x="2" y="2" width="2" height="20"/><rect fill="white" x="4" y="4" width="16" height="4"/><rect fill="white" x="4" y="10" width="9" height="4"/><rect fill="white" x="4" y="16" width="13" height="4"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g transform="matrix(0 1 1 0 0 0)">
    <rect x="11" y="2" width="2" height="20"/><rect fill="white" x="4" y="4" width="16" height="4"/><rect fill="white" x="7.5" y="10" width="9" height="4"/><rect fill="white" x="5.5" y="16" width="13" height="4"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g transform="matrix(0 1 1 0 0 0)">
    <rect x="20" y="2" width="2" height="20"/><rect fill="white" x="4" y="4" width="16" height="4"/><rect fill="white" x="11" y="10" width="9" height="4"/><rect fill="white" x="7" y="16" width="13" height="4"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g>
    <path stroke="white" fill="none" stroke-width="2" d="M2 4h3v16H2M22 4h-3v16h3"/><path d="M6 12l4-4v3h4V8l4 4-4 4v-3h-4v3Z"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="#00e2e8">
  <g transform="matrix(0 1 1 0 0 0)">
    <path stroke="white" fill="none" stroke-width="2" d="M2 4h3v16H2M22 4h-3v16h3"/><path d="M6 12l4-4v3h4V8l4 4-4 4v-3h-4v3Z"/>
  </g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"><title>Undo</title>
<path fill="white" d="M9 6h3c6 0 10 4 10 10v3h-5v-3c0-3.2-1.8-5.3-5-5.3H9V15L1 8.5 9 2Z"/>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"><title>Redo</title>
<g transform="translate(24 0) scale(-1 1)"><path fill="white" d="M9 6h3c6 0 10 4 10 10v3h-5v-3c0-3.2-1.8-5.3-5-5.3H9V15L1 8.5 9 2Z"/></g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"><title>Sound Steps</title>
<g transform="rotate(45 12 12)">
<path fill="white" d="M10 -1 12 -3 14 -1V1H10Z M10 2H14V9H10Z M7 10H17V18L15 20H9L7 18Z M10 21H14V26H10Z"/>
<path fill="#00e2e8" d="M6 8H18V11H6Z"/>
</g>
</svg>)svg",
    R"svg(<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"><title>Include Layout</title>
<path fill="#00e2e8" d="M1 10.5H4V7.5H7V10.5H10V13.5H7V16.5H4V13.5H1Z"/><circle fill="white" cx="12.5" cy="7.6" r="1.65"/><circle fill="white" cx="16.9" cy="7.6" r="1.65"/><circle fill="white" cx="21.3" cy="7.6" r="1.65"/><circle fill="white" cx="12.5" cy="12" r="1.65"/><circle fill="white" cx="16.9" cy="12" r="1.65"/><circle fill="white" cx="21.3" cy="12" r="1.65"/><circle fill="white" cx="12.5" cy="16.4" r="1.65"/><circle fill="white" cx="16.9" cy="16.4" r="1.65"/><circle fill="white" cx="21.3" cy="16.4" r="1.65"/>
</svg>)svg",
  };
}
