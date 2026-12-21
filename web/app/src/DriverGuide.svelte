<script>
  // The adapter's one-time driver setup (Windows: WinUSB with Zadig; Linux: a udev rule; macOS: nothing)
  import Sheet from './widgets/Sheet.svelte';
  import { zh } from './lib/i18n.js';
  let { onback } = $props();
</script>

{#if zh}
<Sheet title="设置网卡（只需一次）" {onback}>
  <div class="guide">
    <p>浏览器只能使用驱动为微软通用 <b>WinUSB</b> 的 USB 设备。Windows 会给网卡安装 Wi-Fi 驱动，所以要用 <b>Zadig</b> 更换一次：</p>
    <ol>
    <li>插入网卡，下载 <a href="https://zadig.akeo.ie/" target="_blank" rel="noopener">Zadig</a>。</li>
    <li>运行它，开启 <b>Options → List All Devices</b>。</li>
    <li>从列表中选网卡（通常显示为 <b>802.11ac NIC</b>），确认 USB ID 为
    <b>2357 0115</b>（T4U v3）、<b>2357 012D</b>（T3U）或 <b>2357 0138</b>（T3U Plus）。</li>
    <li>目标驱动选 <b>WinUSB</b>，点击 <b>Replace Driver</b>（或 Install Driver）。</li>
    <li>回到这里点击 <b>连接</b>。请先关闭其他会用到网卡的程序。</li>
    </ol>
    <h3>Windows 又把驱动换回去了</h3>
    <p>网卡切换到 USB 3 时会重新连接，Windows 此时可能套用自带的 TP-Link／Realtek Wi-Fi 驱动（常来自 Windows 更新），网页就打不开网卡。修复步骤：</p>
    <ol>
    <li>打开 <b>设备管理器</b> →「网络适配器」，找到 <b>TP-Link Wireless MU-MIMO USB Adapter</b>（或 Realtek 802.11ac）。</li>
    <li>右键 →「<b>卸载设备</b>」，<b>勾选「尝试删除此设备的驱动程序」</b>，再点卸载。</li>
    <li>按 Win 键搜索「<b>更改设备安装设置</b>」，选「<b>否</b>」并保存，阻止 Windows 再自动安装驱动。</li>
    <li>拔掉网卡、等 10 秒再插回，用 Zadig 重新安装 <b>WinUSB</b>（同上）。</li>
    <li>网页按 F5 刷新，再点 <b>连接</b>。切换 USB 3 后若要求重新选择网卡，再选一次即可。</li>
    </ol>
    <p class="small dim">之后这张网卡在这台电脑上就不能当普通 Wi-Fi 网卡用。要恢复，把「更改设备安装设置」改回「是」，
    在设备管理器卸载网卡（连同驱动）后重新插入。OpenIPC 的
    <a href="https://docs.openipc.org/use-cases/fpv/net-cards/rtl8812au/" target="_blank" rel="noopener">网卡说明</a>
    也有相同的 Zadig 步骤。</p>
    <h3>Linux</h3>
    <p class="small">不要让内核驱动接管网卡，并允许你的用户访问它：
    <code>sudo modprobe -r rtw88_8822bu</code>（或将 <code>rtw88_8822bu</code> 加入黑名单），再加一条 udev 规则，例如
    <code>{'SUBSYSTEM=="usb", ATTR{idVendor}=="2357", ATTR{idProduct}=="0115|012d|0138", MODE="0666"'}</code>。</p>
    <h3>macOS</h3>
    <p class="small">无需设置。</p>
  </div>
</Sheet>
{:else}
<Sheet title="Set up the adapter (once)" {onback}>
  <div class="guide">
    <p>A browser can only use a USB device that has Microsoft's generic <b>WinUSB</b> driver. Windows gives the
    adapter its Wi-Fi driver, so swap it once with <b>Zadig</b>:</p>
    <ol>
    <li>Plug in the adapter and download <a href="https://zadig.akeo.ie/" target="_blank" rel="noopener">Zadig</a>.</li>
    <li>Run it and turn on <b>Options → List All Devices</b>.</li>
    <li>Pick the adapter from the list (the T4U v3 shows as <b>802.11ac NIC</b>). Check that the USB ID reads
    <b>2357 0115</b> (T4U v3), <b>2357 012D</b> (T3U) or <b>2357 0138</b> (T3U Plus).</li>
    <li>Choose <b>WinUSB</b> as the target driver and click <b>Replace Driver</b> (or Install Driver).</li>
    <li>Come back here and click <b>Connect</b>. Close other programs that use the adapter first.</li>
    </ol>
    <p class="small dim">After this the adapter no longer works as a normal Wi-Fi adapter on this PC. To undo it, open
    Device Manager, uninstall the device (with its driver) and replug it. OpenIPC's
    <a href="https://docs.openipc.org/use-cases/fpv/net-cards/rtl8812au/" target="_blank" rel="noopener">adapter notes</a>
    show the same Zadig steps for other Realtek adapters.</p>
    <h3>Linux</h3>
    <p class="small">Keep the kernel driver off the card and let your user open it:
    <code>sudo modprobe -r rtw88_8822bu</code> (or blacklist <code>rtw88_8822bu</code>), and a udev rule such as
    <code>{'SUBSYSTEM=="usb", ATTR{idVendor}=="2357", ATTR{idProduct}=="0115|012d|0138", MODE="0666"'}</code>.</p>
    <h3>macOS</h3>
    <p class="small">Nothing to set up.</p>
  </div>
</Sheet>
{/if}


<style>
  .guide { overflow-y: auto; padding: 12px 24px 24px; max-width: 760px; font: 400 15px/1.45 var(--sans); color: var(--text2); }
  .guide :global(b) { color: var(--text); font-weight: 600; }
  .guide :global(a) { color: var(--accent); }
  .guide :global(h3) { font: 600 16px var(--sans); color: var(--text); margin: 24px 0 6px; }
  .guide :global(code) { font: 400 13px var(--mono); color: var(--text); background: var(--raised); padding: 1px 5px; border-radius: 4px; overflow-wrap: anywhere; }
  .guide :global(.small) { font-size: 13px; }
  .guide :global(.dim) { color: var(--text3); }
  .guide :global(li) { margin: 4px 0; }
</style>
