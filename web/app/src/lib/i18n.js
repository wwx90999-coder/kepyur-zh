// 网页版简体中文语言包。
// t('English text') 返回对应中文；没有翻译时回退英文（缺条目不影响使用）。
// 语言选择：?lang=zh|en → 设置里保存的选择 → 浏览器首选语言。
// 修改语言后页面重载，网卡会自动重连。

export const ZH = {
  // 启动与错误卡片
  'Use Chrome or Edge': '请使用 Chrome 或 Edge',
  'kepyur needs Chrome or Edge on a computer: this browser cannot reach USB devices (WebUSB).':
    'kepyur 在电脑上需要 Chrome 或 Edge：当前浏览器无法访问 USB 设备（WebUSB）。',
  'kepyur could not set itself up': 'kepyur 无法完成初始化',
  'This browser would not let kepyur install its offline copy, which the receiver needs. Use a normal (not private) Chrome or Edge window with site data allowed, then reload.':
    '当前浏览器不允许 kepyur 安装离线副本，而接收器需要它。请使用普通（非无痕）的 Chrome 或 Edge 窗口并允许站点数据，然后重新加载。',
  'Reload': '重新加载',
  'Getting kepyur ready…': '正在准备 kepyur…',
  'The first visit saves kepyur on this computer, so it also works offline. This takes a few seconds.':
    '首次打开会把 kepyur 保存到本机，之后离线也能用。仅需几秒钟。',
  'Switching the adapter to USB 3…': '正在将网卡切换到 USB 3…',
  'The adapter disconnects and reconnects once. Leave it plugged in.': '网卡会断开并重新连接一次，请勿拔出。',
  'Starting the radio…': '正在启动接收器…',
  'Setting the adapter up as a 5.8 GHz video receiver.': '正在将网卡设置为 5.8 GHz 图传接收器。',
  'The adapter is running at USB 2': '网卡当前运行在 USB 2',
  'Video needs USB 3. Plug the adapter into a USB 3 port (usually blue), not a hub or a USB 2 port, and replug it.':
    '看画面需要 USB 3。请将网卡插入 USB 3 接口（通常为蓝色），不要经过集线器或 USB 2 接口，然后重新插入。',
  'Video needs USB 3. Plug it into a USB-C port that supports USB 3, with a USB 3 OTG cable (look for the SS mark). Most charging cables and hubs are USB 2 only.':
    '看画面需要 USB 3。请插入支持 USB 3 的 USB-C 接口，并使用 USB 3 的 OTG 转接线（找 SS 标志）。多数充电线和集线器仅支持 USB 2。',
  'Try again': '重试',
  'Copy details': '复制详情',
  'Copied': '已复制',
  'Set up the driver (Windows)': '设置驱动（Windows）',
  'Plug in the adapter': '请插入网卡',
  'Plug your TP-Link Archer T4U v3, T3U or T3U Plus into a USB 3 port, then click Connect.':
    '将 TP-Link Archer T4U v3、T3U 或 T3U Plus 插入 USB 3 接口，然后点击「连接」。',
  'Connect': '连接',
  'First time on Windows?': '首次在 Windows 上使用？',
  'Pick the adapter again': '请重新选择网卡',
  'The adapter switched to USB 3 and came back as a new device: the browser needs you to pick it once more.':
    '网卡已切换到 USB 3 并作为新设备重新连接：浏览器需要你再选择一次。',
  'Pick the adapter': '选择网卡',
  'If the chooser does not list it, it did not come back at USB 3: unplug it, wait a few seconds and plug it into another USB 3 port (on a desktop, one on the back of the computer).':
    '如果选择窗口中没有网卡，说明它未能以 USB 3 重新连接：请拔出网卡，等几秒后插到另一个 USB 3 接口（台式机请用机箱后面的接口）。',
  'The adapter did not come back at USB 3': '网卡切换 USB 3 后未恢复',
  'The USB 3 lines of this port, cable or plug did not connect, so the adapter could not reconnect at USB 3. Unplug it, wait a few seconds and plug it into another USB 3 port (on a desktop, one on the back of the computer). On a phone, turn the USB-C plug over and push it in fully (take off the case).':
    '此接口、线缆或插头的 USB 3 引脚未接通，导致网卡无法以 USB 3 重新连接。请拔出网卡，等几秒后插到另一个 USB 3 接口（台式机请用机箱后面的接口）。手机上请把 USB-C 插头翻转后插到底（先取下手机壳）。',
  'Windows has taken the adapter back': 'Windows 接管了网卡驱动',
  'The browser can see the adapter but cannot open it: Windows has put its own Wi-Fi driver back on it (often after the switch to USB 3, or from Windows Update). Remove that driver, stop Windows from installing it again, then set WinUSB with Zadig once more.':
    '浏览器能看到网卡但无法打开：Windows 又装回了它自带的 Wi-Fi 驱动（常发生在切换到 USB 3 之后，或来自 Windows 更新）。请卸载该驱动、阻止 Windows 再次自动安装，然后用 Zadig 重新设置为 WinUSB。',
  'How to fix it': '修复步骤',
  'Switch to USB 3 again': '再次切换到 USB 3',
  'Check at USB 2': 'USB 2 诊断',
  'USB 2 check: scan only, no video': 'USB 2 诊断模式：仅可扫频，无画面',
  'The adapter works, but this link is USB 2, too slow for video. A scan still shows which channels carry a video transmitter and how strong it is.':
    '网卡正常，但当前链路是 USB 2，速度不足以看画面。扫频仍可显示哪些频道有图传信号及其强度。',
  'Could not open the adapter': '无法打开网卡',
  'Close other programs or tabs using it. On Windows, set up the driver first.': '请关闭其他正在使用该网卡的程序或标签页。Windows 上请先设置驱动。',
  'The radio did not start': '接收器未能启动',
  'Unplug the adapter, plug it back in and try again.': '请拔出网卡，重新插入后再试。',
  'Could not connect': '无法连接',
  'The receiver could not start': '接收器无法启动',
  'This browser could not run the receiver. Use a current Chrome or Edge.': '当前浏览器无法运行接收器，请使用新版 Chrome 或 Edge。',
  'The receiver stopped': '接收器已停止',
  'The receiver in this page stopped responding. Try again, or reload the page.': '此页面的接收器无响应，请重试或重新加载页面。',
  'The adapter stopped': '网卡已停止',
  'Permission was denied': 'USB 权限被拒绝',
  'Kepyur needs the adapter to receive video. Try again and tap Allow when Android asks.': 'kepyur 需要网卡才能接收画面。请重试，Android 询问时点「允许」。',
  // 画面视图
  'Adapter unplugged': '网卡已拔出',
  'plug it back in': '请重新插入',
  'Scanning…': '扫频中…',
  'USB link unstable': 'USB 链路不稳定',
  'Tuning': '调谐中',
  'Searching': '搜索中',
  'Signal lost': '信号中断',
  'picture returns by itself': '画面会自动恢复',
  'No signal': '无信号',
  'Weak signal': '信号较弱',
  'check the VTX: powered, not in pit mode, same channel': '请检查图传（VTX）：已通电、非 PIT 模式、频道一致',
  'Fair signal': '信号一般',
  'Good signal': '信号良好',
  'Strong signal': '信号很强',
  'Tune': '调谐',
  'Stats': '统计',
  'Settings': '设置',
  'Full screen (F)': '全屏 (F)',
  'Exit full screen (F)': '退出全屏 (F)',
  'Full screen': '全屏',
  // 频道面板与调谐
  'Channels': '频道',
  'Close channel list': '关闭频道列表',
  'Scanning': '扫频中',
  'step': '第 {a} / {b} 步',
  'Stop': '停止',
  'Scan': '扫频',
  'Rescan': '重新扫频',
  'Last used': '上次使用',
  'Nothing found': '未发现信号',
  'Scan to find your video': '扫频以查找你的图传',
  'Is the drone powered, and its video transmitter on?': '无人机是否已通电？图传（VTX）是否已开启？',
  'Scan looks across the 5.8 GHz bands.': '扫频会搜索整个 5.8 GHz 频段。',
  'Tune manually': '手动调谐',
  'Recent': '最近使用',
  'Watching': '观看中',
  'Live': '有信号',
  'Back': '返回',
  'Analog': '模拟',
  // 设置
  'Video': '画面',
  'Link status': '链路状态',
  'About': '关于',
  'Settings that cost CPU or add latency say so.': '会增加 CPU 占用或延迟的设置会特别标注。',
  'More CPU': '较耗 CPU',
  'Stabilize': '防抖',
  'Steadies a shaking picture from a wing or ground vehicle. The picture is zoomed in slightly. Uses more CPU.':
    '稳定机翼或地面载具造成的抖动画面，画面会略微放大。较耗 CPU。',
  'Diversity': '分集接收',
  'Combine adds both antennas (A and B) together: the steadiest picture through fades, more CPU. Best receives on the better one alone: less CPU.':
    '合并：叠加 A、B 两根天线的信号，信号衰落时画面最稳，较耗 CPU。优选：只用信号较好的那一根，较省 CPU。',
  'Combine': '合并',
  'Best': '优选',
  'Analog rate': '模拟采样率',
  'Analog only. How much the adapter sends over USB, MS/s. 10 halves 20\'s load; 40 doubles it and keeps the adapter\'s blind spot out of the picture, with more CPU. Auto starts at 40 and steps down while the link drops data, until the adapter is plugged in again.':
    '仅适用于模拟。网卡通过 USB 传输的数据量，单位 MS/s。10 是 20 的一半负载；40 翻倍，并将网卡盲点移出画面，但较耗 CPU。自动模式从 40 开始，链路丢数时自动降低，直到网卡重新插入。',
  'If the readout shows dropped frames, turn these off first.': '如果读数显示丢帧，请先关闭这些选项。',
  'Channel · frequency, signal A and B, FPS and latency.': '频道与频率、A/B 天线信号、FPS 与延迟。',
  'Show on video': '显示在画面上',
  'Shown on the video view at all times.': '始终显示在画面视图上。',
  'Show link status on video': '在画面上显示链路状态',
  'Position': '位置',
  'Left and right sit in the black bars beside a 4:3 picture, stacked. Top and bottom run along the screen edge in one line.':
    '左、右会叠放在 4:3 画面旁的黑边中；上、下沿屏幕边缘排成一行。',
  'Left': '左', 'Right': '右', 'Top': '上', 'Bottom': '下',
  'Version': '版本',
  'Adapter': '网卡',
  'Ready': '就绪',
  'Report a problem': '反馈问题',
  "Copies the app's log. Paste it into your report.": '复制应用日志，粘贴到你的反馈中。',
  'Copy log': '复制日志',
  'Developer tools': '开发者工具',
  'USB test': 'USB 测试',
  'Stops video': '会中断画面',
  'Measures adapter throughput for bug reports. For developers.': '测量网卡吞吐量，用于问题反馈。供开发者使用。',
  'Run test': '开始测试',
  'Starting…': '启动中…',
  'Language': '语言',
  'Auto': '自动',
  'on': '开', 'off': '关',
  'Test 20 MS/s 20 s': '测试 20 MS/s 20 秒',
  'Test 40 MS/s 20 s': '测试 40 MS/s 20 秒',
  'Idle': '空闲',
  'Copy report': '复制报告',
};

const KEY = 'kepyur.lang';
const stored = () => { try { return globalThis.localStorage?.getItem(KEY); } catch { return null; } };

// ?lang=zh|en → 设置里保存的选择 → 浏览器首选语言
const pick = () => {
  const q = globalThis.location ? new URLSearchParams(globalThis.location.search).get('lang') : null;
  if (q === 'zh' || q === 'en') return q;
  const s = stored();
  if (s === 'zh' || s === 'en') return s;
  const langs = globalThis.navigator?.languages ?? [globalThis.navigator?.language ?? 'en'];
  return /^zh/i.test(langs[0] ?? '') ? 'zh' : 'en';
};

export const lang = pick();

/** 设置 → 关于 → 语言：保存后重载页面（网卡会自动重连）。 */
export function setLang(l) {
  if (l === lang) return;
  try { globalThis.localStorage?.setItem(KEY, l); } catch {}
  globalThis.location?.reload();
}
export const zh = lang === 'zh';

/** 按当前语言返回文本：有中文翻译时用中文，否则回退英文。 */
export function t(en) {
  return (zh && ZH[en]) || en;
}

/** 围绕数字拼接的短语。 */
export const tf = {
  step: (a, b) => (zh ? `第 ${a} / ${b} 步` : `step ${a} of ${b}`),
  found: (scanning, n) => (zh ? (scanning ? `目前找到 ${n} 个` : `找到 ${n} 个`) : scanning ? `${n} found so far` : `${n} found`),
  seen: (s) => (zh ? `${s} 秒前有信号` : `seen ${s}s ago`),
  listening: (ch) => (zh ? `正在接收 ${ch}` : `listening on ${ch}`),
  bars: (word, l) => (zh ? `${word}，${l} / 4 格` : `${word}, ${l} of 4 bars`),
};
