(() => {
  const viewer = document.createElement("dialog");
  if (!viewer.showModal) return;

  viewer.className = "screenshot-viewer";
  viewer.setAttribute("aria-label", "Full-size screenshot");
  const close = document.createElement("button");
  close.type = "button";
  close.setAttribute("aria-label", "Close screenshot");
  close.textContent = "\u00d7";
  const picture = document.createElement("img");
  viewer.append(close, picture);
  document.body.append(viewer);
  viewer.addEventListener("click", () => viewer.close());

  viewer.addEventListener("close", () => picture.removeAttribute("src"));

  for (const image of document.querySelectorAll("#content img:not(.control-icon)")) {
    if (image.closest("a, button")) continue;

    const button = document.createElement("button");
    button.type = "button";
    button.className = "screenshot-preview";
    const animation = image.dataset.animation;
    const action = animation ? "Play animation: " : "Enlarge ";
    button.setAttribute("aria-label", action + image.alt);
    button.setAttribute("aria-haspopup", "dialog");
    image.replaceWith(button);
    button.append(image);
    button.addEventListener("click", () => {
      viewer.classList.toggle("screenshot", image.classList.contains("screenshot"));
      picture.src = animation || image.src;
      picture.alt = image.alt;
      viewer.showModal();
      viewer.scrollTo(0, 0);
    });
  }
})();
