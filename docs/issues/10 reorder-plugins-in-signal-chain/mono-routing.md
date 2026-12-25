## #10 extension — Mono swaps and single-lead insertion

In 3.0pre63 I can swap a *C1 comp Mono* with its neighbouring *DeEsser
Mono* on either side of a split stereo bus. Once I disconnect a DeEsser,
I have to reconnect two cables to put it back. I'd like to do that in one
gesture using the same *Insert* icon we use for stereo processing.

### Insert a processor on one lead

- Show *Insert* on eligible mono processors. Drag a connected audio lead
  onto the icon to insert the processor between the lead's original endpoints.
  Moving a module on the board continues to reroute cables around it.
- A single lead affects only that channel, even when it comes from a stereo
  output. Dragging the stereo node retains the existing paired insertion.
- For a mono processor, use its mono input and output. For a stereo processor,
  default to *L* and use *R* if *L* is occupied. A channel is free only if
  both its input and output are free. Preserve all existing connections on
  the other channel.
- Start the single-lead drag without *Shift*. Holding *Shift* at mouse-down
  retains the existing stereo cable grab.
- Highlight the proposed input and output while hovering over *Insert*.
  When both channels are free, hold *Shift* to preview the other channel.
  Release *Shift* to restore the default. Dropping uses the highlighted pair.
- If only one channel is free, *Shift* keeps that selection. If neither is
  free, disable the drop. Use *M* and *S* when the exposed ports identify
  Mid and Side. Keep *L* and *R* when those are the reported ports.
- Validate both connections and apply them in one graph update. Cancelling
  or rejecting a drop must leave the original route intact.

### Dual-mono acceptance test

1. Split *Tonal Balance 2* into yellow (L) and blue (R) branches. Put a
   *C1 comp Mono* followed by a *DeEsser Mono* on each branch. Rejoin them
   at the corresponding *Pro-Q 3* inputs.
2. Swap each C1 with its neighbouring DeEsser independently. Check that the
   other branch stays intact and each signal reaches its original input.
3. Restore the original order. Disconnect the blue DeEsser and connect the
   blue C1 directly to *Pro-Q 3 R*. Drag that lead onto the DeEsser's
   *Insert* icon. Verify *C1 → DeEsser → Pro-Q 3 R* in one drop.
4. With a free stereo processor, preview *L*, hold *Shift* and drop on *R*.
   Insert a second lead and verify that only *L* is offered. Repeat with
   *M* and *S* ports where available.

### Swap boundary — Keep mono branches independent

In 3.0pre63 the blue DeEsser's right arrow can move it from before
*Pro-Q 3 R* to after *Pro-Q 3 L*. Suppress that exchange in both directions.
Offer swaps only when both processors have the same width throughout their
main inputs and outputs. In the test above, each DeEsser should offer only
the left arrow towards its C1. Neither stereo junction should offer an
arrow into a mono branch.
