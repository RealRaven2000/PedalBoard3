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

  for (const link of document.querySelectorAll("a.video-preview")) {
    link.setAttribute("aria-haspopup", "dialog");
    link.addEventListener("click", event => {
      if (event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
      event.preventDefault();
      const dialog = document.createElement("dialog");
      dialog.className = "screenshot-viewer video-viewer";
      dialog.setAttribute("aria-label", link.getAttribute("aria-label"));
      const video = document.createElement("video");
      video.src = link.href;
      video.controls = true;
      video.playsInline = true;
      const dismiss = close.cloneNode(true);
      dismiss.setAttribute("aria-label", "Close video");
      dialog.append(video, dismiss);
      document.body.append(dialog);
      dialog.addEventListener("click", e => {
        if (e.target !== video) dialog.close();
      });
      dialog.addEventListener("close", () => {
        video.pause();
        dialog.remove();
      });
      dialog.showModal();
      video.play().catch(() => video.focus());
    });
  }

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
      if (image.dataset.zoomWidth) picture.width = Number(image.dataset.zoomWidth);
      else picture.removeAttribute("width");
      picture.alt = image.alt;
      viewer.showModal();
      viewer.scrollTo(0, 0);
    });
  }
})();
