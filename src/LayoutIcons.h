#pragma once

namespace LayoutIcons
{
  constexpr int firstId = 73100, undoId = firstId + 8;
  constexpr const char* names[] = {
    "Align Left", "Align Horizontal Centre", "Align Right",
    "Align Top", "Align Vertical Centre", "Align Bottom",
    "Equal Horizontal Gaps", "Equal Vertical Gaps"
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
  };
}
