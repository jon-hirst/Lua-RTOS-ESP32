# Can the low-level SPI routines be changed to DMA / asynchronous transfers?

Yes on both — but with very different effort profiles. The key finding: **DMA support already exists in this driver** — it is just disabled for the display.

## DMA, synchronous: nearly free

`spi_ll_bulk_write16` funnels into `spi_master_op()` (`sys/drivers/spi.c:276`), which branches on a per-device `dma` flag (spi.c:281):

- **Register path (current, for the display)** — bit-bangs the SPI peripheral registers in 64-byte chunks, byte-fills into the `SPI_W0` hardware buffers, spin-waits on `SPI_USR`. No DMA at all.
- **IDF path (DMA)** — uses esp-idf's `spi_master`: `spi_bus_initialize(..., SPI_DMA_CH_AUTO)` (spi.c:518) and `spi_device_transmit()` (spi.c:388), chunked to `SPI_MAX_SIZE` (4 KB chunks, spi.c:377). It even handles flash-resident source buffers by copying to RAM (spi.c:357-368).

The ST7789 currently opts out via `SPI_FLAG_NO_DMA` in its `spi_setup()` call (`sys/drivers/st7789.c:154`, applied at spi.c:688). Dropping that flag is essentially the whole change — no API changes needed.

However, there is a reason for that flag: the header comment (spi.c:53-55) says the Lua RTOS team measured esp-idf's `spi_master` as slower than the register path despite DMA, and buggy on DMA *reads*. That comment predates IDF v5, so the practical move is: flip the flag, benchmark `gdisplay.write`-heavy code (e.g. a full-screen font render) on the esp-idf 5.x install, and separately test any read path (the display only writes, so reads are the other devices' concern).

## DMA, asynchronous: real work with a constraint chain

Even on the DMA path the API is blocking — `spi_device_transmit` returns only when the DMA completes. True async (queue a transfer, keep filling pixels meanwhile) needs:

1. **`spi_device_queue_trans` + `spi_device_get_trans_result`** instead of `spi_device_transmit` in `spi_master_op`.
2. **Double buffering in the display stack** — `gdisplay_ll_set_pixel` reuses `buff` immediately after a flush, so a second buffer is needed, ping-ponging with the DMA in flight.
3. **Ordering hazard** — `gdisplay_ll_update` sends CASET/RASET and RAMWR as separate one-byte transactions *before* the data transaction. Today that ordering is guaranteed by blocking. Queued asynchronously, the address-window transaction could run after the data transaction. Fix is the standard `pre_cb` transaction callback technique (DC=1, and window-setup packed ahead of the data transaction).
4. **CS/DC lifecycle** — `spi_ll_select`/`spi_ll_deselect` and the GPIO DC-pin toggling in dgdisplay.c assume completion before returning; with async these must move into transaction callbacks or be removed entirely (IDF manages CS per-transaction).

## Bottom line

The DMA-sync experiment is a flag flip plus benchmarking; DMA-async is a redesign of the dgdisplay update flow (items 2-4 above), and its payoff only materializes if the Lua task can actually overlap fill-and-flush — which in this codebase it mostly can't, because drawing code synchronously re-fills the same transfer buffer and expects the screen to be consistent after each call. Pursue the sync-DMA benchmark first and only consider async if frame-bound SPI time is demonstrably the bottleneck.
