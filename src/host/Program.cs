// 大肥鱼桌宠 v1.5.2 host
// A tiny WinForms + WebView2 shell around the real Live2D c_0120 pet in web/.
// The WebView2 SDK assemblies, native loader and web assets are embedded into the
// single exe by tools/build.ps1; on first launch they are unpacked to LocalAppData.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;
using Microsoft.VisualBasic.FileIO;
using Microsoft.Web.WebView2.Core;
using Microsoft.Win32;

namespace DaFeiYuPet
{
    // Minimal DirectComposition interop: enough to host WebView2's composition
    // controller in a non-layered window so the pet stays fully clickable.
    [ComImport, Guid("C37EA93A-E7AA-450D-B16F-9746CB0407F3"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    internal interface IDCompositionDevice
    {
        [PreserveSig] int Commit();
        [PreserveSig] int WaitForCommitCompletion();
        [PreserveSig] int GetFrameStatistics(IntPtr stats);
        [PreserveSig] int CreateTargetForHwnd(IntPtr hwnd, [MarshalAs(UnmanagedType.Bool)] bool topmost, out IDCompositionTarget target);
        [PreserveSig] int CreateVisual(out IDCompositionVisual visual);
    }
    [ComImport, Guid("EACDD04C-117E-4E17-88F4-D1B12B0E3D89"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    internal interface IDCompositionTarget
    {
        [PreserveSig] int SetRoot(IDCompositionVisual visual);
    }
    [ComImport, Guid("4D93059D-097B-4651-9A60-F0F25116E2F3"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    internal interface IDCompositionVisual
    {
        [PreserveSig] int SetOffsetX(float x);
    }

    internal static class Program
    {
        internal const string Version = "1.5.2";
        internal const string MutexName = "Local\\DaFeiYuPet.SingleInstance";
        internal const string AppTitle = "大肥鱼桌宠";

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool SetDllDirectory(string path);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern IntPtr LoadLibrary(string path);
        [DllImport("user32.dll")]
        private static extern bool SetProcessDpiAwarenessContext(IntPtr value);
        [DllImport("user32.dll")]
        private static extern bool SetProcessDPIAware();

        internal static readonly string LocalRoot =
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Programs", "whale-pet");
        internal static readonly string WebRoot =
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "DaFeiYuPet");

        internal static Stream IconStream()
        {
            return Assembly.GetExecutingAssembly().GetManifestResourceStream("WhalePet.AppIcon.ico");
        }

        private static byte[] ReadResource(string name)
        {
            using (Stream s = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
            {
                if (s == null) throw new Exception("Missing embedded resource: " + name);
                using (MemoryStream ms = new MemoryStream())
                {
                    s.CopyTo(ms);
                    return ms.ToArray();
                }
            }
        }

        private static string Sha256Hex(byte[] data)
        {
            using (SHA256 sha = SHA256.Create())
            {
                byte[] h = sha.ComputeHash(data);
                StringBuilder sb = new StringBuilder(h.Length * 2);
                for (int i = 0; i < h.Length; i++) sb.Append(h[i].ToString("x2"));
                return sb.ToString();
            }
        }

        // Runs before any WebView2 type is loaded, so the embedded assemblies can be resolved.
        private static void PrepareNative()
        {
            Directory.CreateDirectory(LocalRoot);
            Directory.CreateDirectory(WebRoot);
            string runtimeDir = Path.Combine(LocalRoot, "runtime");
            Directory.CreateDirectory(runtimeDir);
            string loader = Path.Combine(runtimeDir, "WebView2Loader.dll");
            byte[] bytes = ReadResource("WhalePet.WebView2Loader.dll");
            bool needWrite = true;
            try
            {
                if (File.Exists(loader) && new FileInfo(loader).Length == bytes.Length)
                {
                    byte[] old = File.ReadAllBytes(loader);
                    needWrite = Sha256Hex(old) != Sha256Hex(bytes);
                }
            }
            catch { }
            if (needWrite) File.WriteAllBytes(loader, bytes);
            SetDllDirectory(runtimeDir);
            LoadLibrary(loader);
        }

        private static Assembly ResolveAssembly(object sender, ResolveEventArgs args)
        {
            try
            {
                string n = new AssemblyName(args.Name).Name;
                if (n == "Microsoft.Web.WebView2.Core")
                    return Assembly.Load(ReadResource("WhalePet." + n + ".dll"));
            }
            catch { }
            return null;
        }

        // Unpacks the embedded web folder to a content-addressed directory and returns it.
        // Setting WHALE_PET_DEV_WEB to a folder skips extraction (handy while editing the page).
        internal static string PrepareWeb()
        {
            string dev = Environment.GetEnvironmentVariable("WHALE_PET_DEV_WEB");
            if (!string.IsNullOrEmpty(dev) && File.Exists(Path.Combine(dev, "index.html"))) return dev;
            byte[] zipBytes = ReadResource("WhalePet.WebAssets.zip");
            string hash = Sha256Hex(zipBytes).Substring(0, 12);
            string dir = Path.Combine(LocalRoot, "web-" + hash);
            if (!File.Exists(Path.Combine(dir, "index.html")))
            {
                string tmp = Path.Combine(LocalRoot, "unpack-" + Process.GetCurrentProcess().Id);
                try
                {
                    if (Directory.Exists(tmp)) Directory.Delete(tmp, true);
                    Directory.CreateDirectory(tmp);
                    string zipPath = Path.Combine(tmp, "web.zip");
                    File.WriteAllBytes(zipPath, zipBytes);
                    string outDir = Path.Combine(tmp, "web");
                    ZipFile.ExtractToDirectory(zipPath, outDir);
                    if (Directory.Exists(dir)) { try { Directory.Delete(dir, true); } catch { } }
                    Directory.Move(outDir, dir);
                }
                finally
                {
                    try { if (Directory.Exists(tmp)) Directory.Delete(tmp, true); } catch { }
                }
            }
            // Best-effort cleanup of older extracted versions (never touch the current one).
            try
            {
                foreach (string old in Directory.GetDirectories(LocalRoot, "web-*"))
                {
                    if (!string.Equals(old, dir, StringComparison.OrdinalIgnoreCase)) Directory.Delete(old, true);
                }
            }
            catch { }
            return dir;
        }

        internal static string PrepareQQHelper()
        {
            string path = Path.Combine(WebRoot, "qq_media.ps1");
            try
            {
                byte[] bytes = ReadResource("WhalePet.qq_media.ps1");
                bool needWrite = true;
                try
                {
                    if (File.Exists(path))
                    {
                        byte[] old = File.ReadAllBytes(path);
                        needWrite = Sha256Hex(old) != Sha256Hex(bytes);
                    }
                }
                catch { }
                if (needWrite)
                {
                    Directory.CreateDirectory(WebRoot);
                    File.WriteAllBytes(path, bytes);
                }
            }
            catch (Exception ex) { Log("qq helper: " + ex.Message); }
            return path;
        }

        internal static void Log(string message)
        {
            try
            {
                string path = Path.Combine(WebRoot, "last-run.log");
                File.AppendAllText(path, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + "  " + message + Environment.NewLine, Encoding.UTF8);
            }
            catch { }
        }

        [STAThread]
        private static void Main(string[] args)
        {
            bool created;
            Mutex mutex = new Mutex(true, MutexName, out created);
            if (!created)
            {
                return;
            }
            try
            {
                AppDomain.CurrentDomain.AssemblyResolve += ResolveAssembly;
                PrepareNative();
                Run(args);
            }
            catch (Exception ex)
            {
                Log("FATAL " + ex);
                MessageBox.Show("大肥鱼桌宠启动失败：\n" + ex.Message, AppTitle, MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
            finally
            {
                try { mutex.ReleaseMutex(); } catch { }
                mutex.Dispose();
            }
        }

        [MethodImpl(MethodImplOptions.NoInlining)]
        private static void Run(string[] args)
        {
            if (Environment.GetEnvironmentVariable("WHALE_PET_NO_DPI") != "1")
            {
                try { SetProcessDpiAwarenessContext(new IntPtr(-4)); }
                catch { try { SetProcessDPIAware(); } catch { } }
            }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new PetForm(args));
        }
    }

    internal sealed class PetForm : Form
    {
        private const int BaseW = 388, BaseH = 344, BaseX = 388, BaseY = 344;
        private const float BaseDpi = 96f;
        private const string HostUrl = "https://whale.local/index.html";
        private const string RegPath = @"Software\DaFeiYuPet";

        private CoreWebView2Environment env;
        private CoreWebView2CompositionController controller;
        private CoreWebView2 core;
        private IDCompositionDevice dcomp;
        private IDCompositionTarget dcompTarget;
        private IDCompositionVisual dcompVisual;
        private NotifyIcon tray;
        private ContextMenuStrip menu;
        private ContextMenuStrip dropMenu;

        private bool webReady;
        private bool autoOn = true;
        private int zoomPct = 100;
        private float dpi = 1f;
        private bool dragging;
        private Point dragOffset;
        private System.Windows.Forms.Timer dragTimer;
        private Icon icon;
        private bool closing;
        private int dragTick;
        private bool musicBusy;
        private string musicSource = "netease";
        private System.Windows.Forms.Timer awayTimer;
        private bool webInitStarted;
        private bool idlePauseEnabled = true;
        private int idleThresholdSec = 300;
        private long idleThresholdMs = 300000;
        private DateTime idleGraceUtc = DateTime.MinValue;
        private bool awayBySession;
        private bool awaySleeping;
        private bool awayApplied;
        private bool awayBusy;
        private string awaySleepReason = "";
        private string awayWakeReason = "";

        [DllImport("user32.dll")]
        private static extern bool SetProcessDpiAwarenessContext(IntPtr value);
        [DllImport("user32.dll")]
        private static extern bool SetProcessDPIAware();
        [DllImport("user32.dll")]
        private static extern uint GetDpiForSystem();
        [DllImport("user32.dll")]
        private static extern uint GetDpiForWindow(IntPtr hwnd);
        [DllImport("user32.dll")]
        private static extern IntPtr SendMessage(IntPtr hwnd, uint msg, IntPtr wParam, IntPtr lParam);
        [DllImport("user32.dll")]
        private static extern bool ReleaseCapture();
        [DllImport("user32.dll", SetLastError = true)]
        private static extern bool ChangeWindowMessageFilterEx(IntPtr hwnd, uint msg, uint action, IntPtr changeInfo);
        [DllImport("dcomp.dll")]
        private static extern int DCompositionCreateDevice(IntPtr dxgiDevice, ref Guid iid, out IntPtr device);
        [DllImport("user32.dll")]
        private static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")]
        private static extern bool SetForegroundWindow(IntPtr hWnd);
        [DllImport("user32.dll")]
        private static extern bool BringWindowToTop(IntPtr hWnd);
        [DllImport("user32.dll")]
        private static extern bool AttachThreadInput(uint idAttach, uint idAttachTo, bool fAttach);
        [DllImport("user32.dll")]
        private static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
        [DllImport("kernel32.dll")]
        private static extern uint GetCurrentThreadId();
        [DllImport("user32.dll")]
        private static extern bool IsIconic(IntPtr hWnd);
        [DllImport("user32.dll")]
        private static extern bool IsWindowVisible(IntPtr hWnd);
        [DllImport("user32.dll")]
        private static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
        [DllImport("user32.dll", CharSet = CharSet.Unicode)]
        private static extern int GetClassName(IntPtr hWnd, StringBuilder sb, int max);
        [DllImport("user32.dll", CharSet = CharSet.Unicode)]
        private static extern int GetWindowText(IntPtr hWnd, StringBuilder sb, int max);
        private delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);
        [DllImport("user32.dll")]
        private static extern bool EnumWindows(EnumWindowsProc cb, IntPtr lParam);
        private const uint WM_NCLBUTTONDOWN = 0x00A1;
        private const int HTCAPTION = 2;

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        private struct SHFILEOPSTRUCT
        {
            public IntPtr hwnd;
            public uint wFunc;
            public string pFrom;
            public string pTo;
            public ushort fFlags;
            [MarshalAs(UnmanagedType.Bool)] public bool fAnyOperationsAborted;
            public IntPtr hNameMappings;
            public string lpszProgressTitle;
        }
        [DllImport("shell32.dll", CharSet = CharSet.Unicode)]
        private static extern int SHFileOperation(ref SHFILEOPSTRUCT op);
        private const uint FO_DELETE = 3;
        private const ushort FOF_ALLOWUNDO = 0x40, FOF_NOCONFIRMATION = 0x10, FOF_SILENT = 0x4, FOF_NOERRORUI = 0x400;

        [DllImport("advapi32.dll", SetLastError = true)]
        private static extern bool OpenProcessToken(IntPtr hProcess, uint access, out IntPtr token);
        [DllImport("advapi32.dll", SetLastError = true)]
        private static extern bool GetTokenInformation(IntPtr token, int infoClass, IntPtr info, int len, out int retLen);
        [DllImport("advapi32.dll", SetLastError = true)]
        private static extern IntPtr GetSidSubAuthorityCount(IntPtr sid);
        [DllImport("advapi32.dll", SetLastError = true)]
        private static extern IntPtr GetSidSubAuthority(IntPtr sid, uint index);
        [DllImport("kernel32.dll")]
        private static extern IntPtr GetCurrentProcess();
        [DllImport("kernel32.dll")]
        private static extern bool CloseHandle(IntPtr handle);
        [StructLayout(LayoutKind.Sequential)]
        private struct LASTINPUTINFO { public uint cbSize; public uint dwTime; }
        [DllImport("user32.dll")]
        private static extern bool GetLastInputInfo(ref LASTINPUTINFO plii);
        [DllImport("wtsapi32.dll", SetLastError = true)]
        private static extern bool WTSRegisterSessionNotification(IntPtr hWnd, int dwFlags);
        [DllImport("wtsapi32.dll")]
        private static extern bool WTSUnRegisterSessionNotification(IntPtr hWnd);
        private const int WM_WTSSESSION_CHANGE = 0x02B1;
        private const int WTS_CONSOLE_CONNECT = 1, WTS_CONSOLE_DISCONNECT = 2, WTS_REMOTE_CONNECT = 3, WTS_REMOTE_DISCONNECT = 4;
        private const int WTS_SESSION_LOGON = 5, WTS_SESSION_LOGOFF = 6, WTS_SESSION_LOCK = 7, WTS_SESSION_UNLOCK = 8;

        public PetForm(string[] args)
        {
            Text = Program.AppTitle;
            FormBorderStyle = FormBorderStyle.None;
            ShowInTaskbar = false;
            TopMost = true;
            StartPosition = FormStartPosition.Manual;
            AutoScaleMode = AutoScaleMode.None;
            AllowDrop = true;
            KeyPreview = true;

            dpi = GetDpiForSystem() / BaseDpi;
            if (dpi <= 0.5f)
            {
                using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) dpi = g.DpiX / BaseDpi;
            }
            if (dpi < 1f) dpi = 1f;
            if (dpi > 3f) dpi = 3f;

            LoadSettings();
            string idleEnv = Environment.GetEnvironmentVariable("WHALE_PET_IDLE_PAUSE_SECONDS");
            int idleArg;
            if (!string.IsNullOrEmpty(idleEnv) && int.TryParse(idleEnv, out idleArg))
            {
                if (idleArg < 0) idleArg = 0;
                if (idleArg > 86400) idleArg = 86400;
                idleThresholdSec = idleArg;
            }
            idlePauseEnabled = idleThresholdSec > 0;
            idleThresholdMs = idleThresholdSec * 1000L;
            ComputeSize();
            SetInitialLocation();
            Program.Log("startup dpi=" + dpi + " size=" + Size.Width + "x" + Size.Height + " loc=" + Location.X + "," + Location.Y + " screen=" + Screen.PrimaryScreen.WorkingArea);

            try
            {
                using (Stream s = Program.IconStream())
                {
                    if (s != null) icon = new Icon(s);
                }
            }
            catch (Exception ex) { Program.Log("icon: " + ex.Message); }
            if (icon != null) Icon = icon;

            DragEnter += DragEnterHandler;
            DragOver += DragOverHandler;
            DragLeave += DragLeaveHandler;
            DragDrop += DragDropHandler;
            // Allow WM_DROPFILES from lower-integrity windows too (explorer is normally medium).
            try
            {
                ChangeWindowMessageFilterEx(this.Handle, 0x0233, 1, IntPtr.Zero);
                ChangeWindowMessageFilterEx(this.Handle, 0x0049, 1, IntPtr.Zero);
            }
            catch { }
            try
            {
                if (!WTSRegisterSessionNotification(this.Handle, 0)) Program.Log("wts register failed err=" + Marshal.GetLastWin32Error());
            }
            catch (Exception ex) { Program.Log("wts register: " + ex.Message); }

            dragTimer = new System.Windows.Forms.Timer();
            dragTimer.Interval = 15;
            dragTimer.Tick += delegate { OnDragTick(); };
            awayTimer = new System.Windows.Forms.Timer();
            awayTimer.Interval = 1000;
            awayTimer.Tick += delegate { OnAwayTick(); };
            awayTimer.Start();

            BuildMenu();
            tray = new NotifyIcon();
            if (icon != null) tray.Icon = icon;
            tray.Text = Program.AppTitle;
            tray.ContextMenuStrip = menu;
            tray.Visible = true;
            tray.MouseClick += delegate(object s, MouseEventArgs e)
            {
                if (awaySleeping) WakeNow("tray");
                if (e.Button == MouseButtons.Left) SendCmd("greet");
                else if (e.Button == MouseButtons.Right) { UpdateChecks(); menu.Show(Cursor.Position); }
            };
            menu.Opening += delegate { if (awaySleeping) WakeNow("menu"); UpdateChecks(); };

            Shown += async delegate
            {
                if (webInitStarted) return;
                webInitStarted = true;
                await InitWeb();
            };
            FormClosing += delegate(object s, FormClosingEventArgs e)
            {
                closing = true;
                if (awayTimer != null) awayTimer.Stop();
                try { WTSUnRegisterSessionNotification(this.Handle); } catch { }
                StopDrag();
                if (tray != null) { tray.Visible = false; tray.Dispose(); tray = null; }
                try { if (core != null) core.WebMessageReceived -= OnWebMessage; } catch { }
            };
            FormClosed += delegate
            {
                try { icon.Dispose(); } catch { }
                try { if (controller != null) controller.Close(); } catch { }
                try { if (awayTimer != null) awayTimer.Dispose(); } catch { }
                try { if (dcompVisual != null) Marshal.ReleaseComObject(dcompVisual); } catch { }
                try { if (dcompTarget != null) Marshal.ReleaseComObject(dcompTarget); } catch { }
                try { if (dcomp != null) Marshal.ReleaseComObject(dcomp); } catch { }
            };
        }

        // WS_EX_NOREDIRECTIONBITMAP: no GDI backing surface; all pixels come from
        // DirectComposition/WebView2, giving true per-pixel alpha without WS_EX_LAYERED
        // (which would make the whole window click-through).
        protected override CreateParams CreateParams
        {
            get
            {
                CreateParams cp = base.CreateParams;
                cp.ExStyle |= 0x00200000;
                cp.ExStyle |= 0x00000080;
                return cp;
            }
        }
        protected override void OnPaintBackground(PaintEventArgs e) { }
        protected override bool ShowWithoutActivation { get { return true; } }

        private void ForwardMouse(CoreWebView2MouseEventKind kind, int keys, int data, Point pt)
        {
            try
            {
                controller.SendMouseInput(kind, (CoreWebView2MouseEventVirtualKeys)(keys & 0xFF), (uint)data, pt);
            }
            catch (Exception ex) { Program.Log("mouse: " + ex.Message); }
        }

        protected override void WndProc(ref Message m)
        {
            if (m.Msg == WM_WTSSESSION_CHANGE)
            {
                try { HandleSessionChange((int)m.WParam.ToInt64()); } catch { }
            }
            if (controller != null && core != null && m.Msg >= 0x0200 && m.Msg <= 0x020E)
            {
                long lp = m.LParam.ToInt64();
                int x = (short)(lp & 0xFFFF);
                int y = (short)((lp >> 16) & 0xFFFF);
                int keys = (int)(m.WParam.ToInt64() & 0xFF);
                switch (m.Msg)
                {
                    case 0x0200: // WM_MOUSEMOVE
                        ForwardMouse(CoreWebView2MouseEventKind.Move, keys, 0, new Point(x, y));
                        m.Result = IntPtr.Zero; return;
                    case 0x0201: // WM_LBUTTONDOWN
                        Capture = true;
                        ForwardMouse(CoreWebView2MouseEventKind.LeftButtonDown, keys, 0, new Point(x, y));
                        m.Result = IntPtr.Zero; return;
                    case 0x0202: // WM_LBUTTONUP
                        ForwardMouse(CoreWebView2MouseEventKind.LeftButtonUp, keys, 0, new Point(x, y));
                        Capture = false;
                        if (dragging) StopDrag();
                        m.Result = IntPtr.Zero; return;
                    case 0x0204: // WM_RBUTTONDOWN
                        ForwardMouse(CoreWebView2MouseEventKind.RightButtonDown, keys, 0, new Point(x, y));
                        m.Result = IntPtr.Zero; return;
                    case 0x0205: // WM_RBUTTONUP
                        ForwardMouse(CoreWebView2MouseEventKind.RightButtonUp, keys, 0, new Point(x, y));
                        m.Result = IntPtr.Zero; return;
                    case 0x020A: // WM_MOUSEWHEEL
                        {
                            int delta = (short)((m.WParam.ToInt64() >> 16) & 0xFFFF);
                            if ((Control.ModifierKeys & Keys.Control) == Keys.Control)
                            {
                                SetZoom(zoomPct + (delta > 0 ? 5 : -5), Cursor.Position);
                            }
                            else
                            {
                                Point cp = PointToClient(new Point(x, y));
                                ForwardMouse(CoreWebView2MouseEventKind.Wheel, keys, delta, cp);
                            }
                            m.Result = IntPtr.Zero; return;
                        }
                }
            }
            else if (m.Msg == 0x0014) // WM_ERASEBKGND: nothing to erase, no GDI surface
            {
                m.Result = (IntPtr)1; return;
            }
            base.WndProc(ref m);
        }

        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            if (controller != null)
            {
                try { controller.Bounds = new Rectangle(0, 0, ClientSize.Width, ClientSize.Height); } catch { }
            }
        }

        private void LoadSettings()
        {
            try
            {
                using (RegistryKey k = Registry.CurrentUser.OpenSubKey(RegPath))
                {
                    if (k != null)
                    {
                        object z = k.GetValue("Zoom");
                        if (z is int) zoomPct = (int)z;
                        object a = k.GetValue("Auto");
                        if (a is int) autoOn = ((int)a) != 0;
                        string ms = k.GetValue("MusicSource") as string;
                        if (ms == "qq" || ms == "netease") musicSource = ms;
                    }
                }
            }
            catch { }
            if (zoomPct < 50) zoomPct = 50;
            if (zoomPct > 200) zoomPct = 200;
        }
        private void SaveZoom()
        {
            try
            {
                using (RegistryKey k = Registry.CurrentUser.CreateSubKey(RegPath)) k.SetValue("Zoom", zoomPct, RegistryValueKind.DWord);
            }
            catch { }
        }
        private void SaveAuto()
        {
            try
            {
                using (RegistryKey k = Registry.CurrentUser.CreateSubKey(RegPath)) k.SetValue("Auto", autoOn ? 1 : 0, RegistryValueKind.DWord);
            }
            catch { }
        }
        private void SaveMusicSource()
        {
            try
            {
                using (RegistryKey k = Registry.CurrentUser.CreateSubKey(RegPath)) k.SetValue("MusicSource", musicSource, RegistryValueKind.String);
            }
            catch { }
        }

        private void ComputeSize()
        {
            float s = dpi * zoomPct / 100f;
            ClientSize = new Size((int)Math.Round(BaseW * s), (int)Math.Round(BaseH * s));
        }
        private void SetInitialLocation()
        {
            Rectangle wa = Screen.PrimaryScreen.WorkingArea;
            Location = new Point(wa.Right - Width, wa.Bottom - Height);
        }

        private Rectangle CurrentScreen()
        {
            return Screen.FromControl(this).WorkingArea;
        }
        private Point ClampLocation(Point p, Size size)
        {
            Rectangle wa = CurrentScreen();
            int x = Math.Max(wa.Left, Math.Min(p.X, wa.Right - size.Width));
            int y = Math.Max(wa.Top, Math.Min(p.Y, wa.Bottom - size.Height));
            return new Point(x, y);
        }
        private void BringHome()
        {
            Rectangle wa = Screen.PrimaryScreen.WorkingArea;
            Location = new Point(wa.Right - Width, wa.Bottom - Height);
        }

        private async System.Threading.Tasks.Task InitWeb()
        {
            try
            {
                string webDir = Program.PrepareWeb();
                string dataDir = Path.Combine(Program.WebRoot, "WebView2");
                Directory.CreateDirectory(dataDir);
                // Lowest-memory WebView2 configuration measured on this machine: one
                // browser process, software rendering, low-end mode and a small JS heap.
                // Trade-off: a real Chromium runtime still costs hundreds of MB; the old
                // native GDI pet used ~14 MB. Override with WHALE_PET_BROWSER_ARGS if needed.
                string browserArgs = "--single-process --disable-gpu --enable-low-end-device-mode --disable-dev-shm-usage --no-sandbox --js-flags=--max-old-space-size=16 --optimize-for-size --disable-accelerated-2d-canvas --disable-background-networking --mute-audio --disable-features=msWebOOUI,msPdfOOUI,msSmartScreenProtection,CalculateNativeWinOcclusion,BackForwardCache,MediaEngagementBypassAutoplayPolicies,PaintHolding";
                string extraArgs = Environment.GetEnvironmentVariable("WHALE_PET_BROWSER_ARGS");
                if (!string.IsNullOrEmpty(extraArgs)) browserArgs = extraArgs;
                CoreWebView2EnvironmentOptions options = new CoreWebView2EnvironmentOptions(browserArgs, null, null, false, null);
                env = await CoreWebView2Environment.CreateAsync(null, dataDir, options);
                controller = await env.CreateCoreWebView2CompositionControllerAsync(this.Handle);
                controller.DefaultBackgroundColor = Color.Transparent;
                // We implement the OLE drop target on the Form itself (the
                // composition window has no child HWNDs).  WebView2's own
                // external-drop handler must be switched off or it swallows
                // Explorer drags before WinForms ever sees them.
                controller.AllowExternalDrop = false;
                controller.Bounds = new Rectangle(0, 0, ClientSize.Width, ClientSize.Height);
                controller.RasterizationScale = dpi;
                controller.ShouldDetectMonitorScaleChanges = false;

                Guid iid = typeof(IDCompositionDevice).GUID;
                IntPtr devicePtr;
                int hr = DCompositionCreateDevice(IntPtr.Zero, ref iid, out devicePtr);
                if (hr != 0) throw new Exception("DCompositionCreateDevice 0x" + hr.ToString("X8"));
                dcomp = (IDCompositionDevice)Marshal.GetObjectForIUnknown(devicePtr);
                Marshal.Release(devicePtr);
                hr = dcomp.CreateTargetForHwnd(this.Handle, true, out dcompTarget);
                if (hr != 0) throw new Exception("CreateTargetForHwnd 0x" + hr.ToString("X8"));
                hr = dcomp.CreateVisual(out dcompVisual);
                if (hr != 0) throw new Exception("CreateVisual 0x" + hr.ToString("X8"));
                hr = dcompTarget.SetRoot(dcompVisual);
                if (hr != 0) throw new Exception("SetRoot 0x" + hr.ToString("X8"));
                controller.RootVisualTarget = dcompVisual;
                hr = dcomp.Commit();
                if (hr != 0) throw new Exception("DComp Commit 0x" + hr.ToString("X8"));

                core = controller.CoreWebView2;
                try { core.MemoryUsageTargetLevel = CoreWebView2MemoryUsageTargetLevel.Low; } catch { }
                core.Settings.IsStatusBarEnabled = false;
                core.Settings.AreDefaultContextMenusEnabled = false;
                core.Settings.AreDevToolsEnabled = false;
                core.Settings.IsZoomControlEnabled = false;
                core.Settings.IsPinchZoomEnabled = false;
                core.Settings.IsBuiltInErrorPageEnabled = true;
                core.SetVirtualHostNameToFolderMapping("whale.local", webDir, CoreWebView2HostResourceAccessKind.Allow);
                core.WebMessageReceived += OnWebMessage;
                core.NavigationCompleted += delegate(object s, CoreWebView2NavigationCompletedEventArgs e)
                {
                    if (!e.IsSuccess) Program.Log("navigation failed: " + e.WebErrorStatus);
                };
                core.ProcessFailed += delegate(object s, CoreWebView2ProcessFailedEventArgs e)
                {
                    Program.Log("webview process failed: " + e.ProcessFailedKind);
                };
                Program.Log("composition page navigating");
                core.Navigate(HostUrl);
            }
            catch (Exception ex)
            {
                Program.Log("init failed: " + ex);
                core = null;
                if (!closing)
                {
                    MessageBox.Show("大肥鱼没能醒来：\n" + ex.Message + "\n\n请确认系统已安装 Microsoft Edge WebView2 Runtime。", Program.AppTitle, MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }
        }

        /* ----------------------------- bridge helpers ----------------------------- */
        private void SendRaw(string json)
        {
            if (closing || core == null) return;
            try { core.PostWebMessageAsJson(json); } catch { }
        }
        private static string Js(string s)
        {
            if (s == null) s = "";
            StringBuilder sb = new StringBuilder(s.Length + 8);
            sb.Append('"');
            foreach (char c in s)
            {
                switch (c)
                {
                    case '\\': sb.Append("\\\\"); break;
                    case '"': sb.Append("\\\""); break;
                    case '\n': sb.Append("\\n"); break;
                    case '\r': sb.Append("\\r"); break;
                    case '\t': sb.Append("\\t"); break;
                    default:
                        if (c < 32) sb.Append("\\u").Append(((int)c).ToString("x4")); else sb.Append(c);
                        break;
                }
            }
            sb.Append('"');
            return sb.ToString();
        }
        private void SendCmd(string cmd)
        {
            SendRaw("{\"cmd\":" + Js(cmd) + "}");
        }
        private void SendAction(string name) { SendRaw("{\"cmd\":\"action\",\"name\":" + Js(name) + "}"); }
        private void SendExpr(string name) { SendRaw("{\"cmd\":\"expression\",\"name\":" + Js(name) + "}"); }
        private void SendNotice(string text) { SendRaw("{\"cmd\":\"notice\",\"text\":" + Js(text) + "}"); }
        private void SendAuto() { SendRaw("{\"cmd\":\"setAuto\",\"on\":" + (autoOn ? "true" : "false") + "}"); }

        private void OnWebMessage(object sender, CoreWebView2WebMessageReceivedEventArgs e)
        {
            try
            {
                string json = e.TryGetWebMessageAsString();
                if (string.IsNullOrEmpty(json)) return;
                Dictionary<string, object> d = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(json);
                if (d == null) return;
                object c;
                if (!d.TryGetValue("cmd", out c) || c == null) return;
                string cmd = c.ToString();
                switch (cmd)
                {
                    case "ready":
                        webReady = true;
                        idleGraceUtc = DateTime.UtcNow.AddMilliseconds(idleThresholdMs);
                        Program.Log("page ready");
                        if (!autoOn) SendAuto();
                        UpdateChecks();
                        break;
                    case "dragStart":
                        BeginDrag();
                        break;
                    case "dragMove":
                        break;
                    case "dragEnd":
                        StopDrag();
                        break;
                    case "menu":
                        if (!dragging) { UpdateChecks(); menu.Show(Cursor.Position); }
                        break;
                    case "zoomIn":
                        SetZoom(zoomPct + 5, Cursor.Position);
                        break;
                    case "zoomOut":
                        SetZoom(zoomPct - 5, Cursor.Position);
                        break;
                    case "musicQuery":
                        QueueMusic("query", null);
                        break;
                    case "musicSource":
                        {
                            object sid;
                            string wanted = d.TryGetValue("id", out sid) && sid != null ? sid.ToString() : "netease";
                            QueueMusic("source", wanted);
                        }
                        break;
                    case "musicPrev":
                        QueueMusic("prev", null);
                        break;
                    case "musicNext":
                        QueueMusic("next", null);
                        break;
                    case "musicToggle":
                        QueueMusic("toggle", null);
                        break;
                    case "autoChanged":
                        // reserved for future page-driven toggles
                        break;
                }
            }
            catch (Exception ex) { Program.Log("message: " + ex.Message); }
        }

        /* ----------------------- away / sleep (v1.5.1) ----------------------- */
        private static int GetIdleSeconds()
        {
            try
            {
                LASTINPUTINFO lii = new LASTINPUTINFO();
                lii.cbSize = (uint)Marshal.SizeOf(typeof(LASTINPUTINFO));
                if (GetLastInputInfo(ref lii))
                {
                    uint idle = unchecked((uint)Environment.TickCount - lii.dwTime);
                    return (int)(idle / 1000u);
                }
            }
            catch { }
            return 0;
        }

        private void HandleSessionChange(int reason)
        {
            bool away = reason == WTS_SESSION_LOCK || reason == WTS_CONSOLE_DISCONNECT || reason == WTS_REMOTE_DISCONNECT || reason == WTS_SESSION_LOGOFF;
            bool back = reason == WTS_SESSION_UNLOCK || reason == WTS_CONSOLE_CONNECT || reason == WTS_REMOTE_CONNECT || reason == WTS_SESSION_LOGON;
            Program.Log("wts session change reason=" + reason);
            if (away)
            {
                awayBySession = true;
                RequestAwaySleep("session-" + reason);
            }
            else if (back)
            {
                awayBySession = false;
                idleGraceUtc = DateTime.UtcNow.AddMilliseconds(idleThresholdMs);
                RequestAwayWake("session-" + reason);
            }
        }

        private void WakeNow(string reason)
        {
            awayBySession = false;
            idleGraceUtc = DateTime.UtcNow.AddMilliseconds(idleThresholdMs);
            if (awaySleeping) RequestAwayWake(reason);
        }

        private void OnAwayTick()
        {
            if (closing || IsDisposed || !webReady) return;
            if (awayBySession)
            {
                if (!awaySleeping) RequestAwaySleep("session");
                return;
            }
            if (!idlePauseEnabled)
            {
                if (awaySleeping) RequestAwayWake("idle-disabled");
                return;
            }
            if (awaySleeping)
            {
                if (GetIdleSeconds() < idleThresholdSec) RequestAwayWake("activity");
                return;
            }
            if (DateTime.UtcNow < idleGraceUtc) return;
            int idle = GetIdleSeconds();
            if (idle >= idleThresholdSec) RequestAwaySleep("idle-" + idle + "s");
        }

        private void RequestAwaySleep(string reason)
        {
            if (closing || IsDisposed || !webReady || awaySleeping) return;
            awaySleeping = true;
            awaySleepReason = reason;
            Program.Log("away sleep request: " + reason + " idle=" + GetIdleSeconds() + "s");
            EnsureAwayLoop();
        }

        private void RequestAwayWake(string reason)
        {
            if (!awaySleeping) return;
            awaySleeping = false;
            awayWakeReason = reason;
            Program.Log("away wake request: " + reason);
            EnsureAwayLoop();
        }

        private void EnsureAwayLoop()
        {
            if (awayBusy) return;
            awayBusy = true;
            ProcessAwayLoop();
        }

        private async void ProcessAwayLoop()
        {
            try
            {
                while (awaySleeping != awayApplied)
                {
                    if (awaySleeping)
                    {
                        await ApplyAwaySleepAsync();
                        awayApplied = true;
                    }
                    else
                    {
                        await ApplyAwayWakeAsync();
                        awayApplied = false;
                    }
                }
            }
            catch (Exception ex) { Program.Log("away loop: " + ex.Message); }
            finally
            {
                awayBusy = false;
                if (!closing && awaySleeping != awayApplied) EnsureAwayLoop();
            }
        }

        private async System.Threading.Tasks.Task ApplyAwaySleepAsync()
        {
            Program.Log("away enter: " + awaySleepReason);
            try
            {
                StopDrag();
                if (menu != null) menu.Hide();
                if (dropMenu != null) dropMenu.Hide();
            }
            catch { }
            if (webReady && core != null && controller != null)
            {
                try { await core.ExecuteScriptAsync("window.pet && window.pet.sleep && window.pet.sleep();"); }
                catch (Exception ex) { Program.Log("away sleep js: " + ex.Message); }
                try { controller.IsVisible = false; }
                catch (Exception ex) { Program.Log("away sleep hide web: " + ex.Message); }
            }
            try { Hide(); } catch { }
            if (webReady && core != null)
            {
                try
                {
                    System.Threading.Tasks.Task<bool> suspend = core.TrySuspendAsync();
                    System.Threading.Tasks.Task done = await System.Threading.Tasks.Task.WhenAny(suspend, System.Threading.Tasks.Task.Delay(1500));
                    if (done == suspend)
                        Program.Log("away suspended ok=" + suspend.Result + " isSuspended=" + core.IsSuspended);
                    else
                        Program.Log("away suspend timeout");
                }
                catch (Exception ex) { Program.Log("away suspend: " + ex.Message); }
            }
            try { GC.Collect(); GC.WaitForPendingFinalizers(); GC.Collect(); } catch { }
        }

        private async System.Threading.Tasks.Task ApplyAwayWakeAsync()
        {
            Program.Log("away leave: " + awayWakeReason);
            try { Show(); } catch (Exception ex) { Program.Log("away show: " + ex.Message); }
            try
            {
                if (core != null && core.IsSuspended)
                {
                    core.Resume();
                    Program.Log("away resumed");
                }
            }
            catch (Exception ex) { Program.Log("away resume: " + ex.Message); }
            try { if (controller != null) controller.IsVisible = true; } catch (Exception ex) { Program.Log("away show web: " + ex.Message); }
            try
            {
                if (webReady && core != null)
                {
                    await System.Threading.Tasks.Task.Delay(80);
                    await core.ExecuteScriptAsync("window.pet && window.pet.wake && window.pet.wake();");
                }
            }
            catch (Exception ex) { Program.Log("away wake js: " + ex.Message); }
            Program.Log("away awake");
        }

        private void BeginDrag()
        {
            Point cur = Cursor.Position;
            dragOffset = new Point(cur.X - Left, cur.Y - Top);
            dragging = true;
            dragTick = 0;
            dragTimer.Start();
        }
        private void StopDrag()
        {
            dragging = false;
            if (dragTimer != null) dragTimer.Stop();
        }
        private void OnDragTick()
        {
            if (!dragging) { dragTimer.Stop(); return; }
            Point cur = Cursor.Position;
            Point want = new Point(cur.X - dragOffset.X, cur.Y - dragOffset.Y);
            Point p = ClampLocation(want, Size);
            if (p != Location)
            {
                Location = p;
                dragTick++;
            }
        }

        /* ------------------------------- zoom ------------------------------- */
        private void SetZoom(int pct, Point? anchor)
        {
            if (pct < 50) pct = 50;
            if (pct > 200) pct = 200;
            if (pct == zoomPct) return;
            Rectangle old = Bounds;
            int oldPct = zoomPct;
            zoomPct = pct;
            float s = dpi * zoomPct / 100f;
            Size ns = new Size((int)Math.Round(BaseW * s), (int)Math.Round(BaseH * s));
            Point loc;
            if (anchor.HasValue)
            {
                double fx = (anchor.Value.X - old.Left) / (double)old.Width;
                double fy = (anchor.Value.Y - old.Top) / (double)old.Height;
                loc = new Point((int)Math.Round(anchor.Value.X - fx * ns.Width), (int)Math.Round(anchor.Value.Y - fy * ns.Height));
            }
            else
            {
                // Keep the bottom-right (home) corner fixed when choosing a preset.
                loc = new Point(old.Right - ns.Width, old.Bottom - ns.Height);
            }
            Size = ns;
            Location = ClampLocation(loc, ns);
            SaveZoom();
            UpdateChecks();
            Program.Log("zoom " + oldPct + " -> " + zoomPct + " size " + ns.Width + "x" + ns.Height);
            if (webReady) SendNotice("大小调到 " + zoomPct + "% 啦～");
        }

        /* ------------------------------- menu ------------------------------- */
        private readonly string[] motionItems = new string[] {
            "Hammer", "BubbleGum", "SprayWater", "OpenCase", "Selfie", "SelfieQuick", "Ketchup"
        };
        private readonly string[] motionLabels = new string[] {
            "锤子", "吹泡泡糖", "鲸鱼喷水", "掏手机", "自拍", "快速自拍", "挤番茄酱"
        };
        private readonly string[] exprItems = new string[] {
            "脸红", "爱心眼", "星星眼", "情绪花花", "心跳", "开心兴奋", "悲伤", "大哭", "生气", "晕晕", "流汗",
            "问号", "感叹号", "阴暗", "调皮", "闭眼口水", "吐魂", "吐舌", "呆呆眼", "冒爱心",
            "圆眼镜", "方眼镜", "椭圆眼镜", "墨镜", "头箍", "单边马尾", "蝴蝶结贴纸", "猫猫贴纸", "兔兔贴纸",
            "头顶鲸", "双手比耶", "喵喵手", "手机换色"
        };
        private ToolStripMenuItem autoMenuItem;

        private ToolStripMenuItem MakeItem(string text, EventHandler onClick)
        {
            ToolStripMenuItem it = new ToolStripMenuItem(text);
            it.Click += onClick;
            return it;
        }
        private ContextMenuStrip MakeMenu()
        {
            ContextMenuStrip m = new ContextMenuStrip();
            m.Font = new Font("Microsoft YaHei UI", 9.5f);
            m.ShowImageMargin = false;
            return m;
        }
        private void BuildMenu()
        {
            menu = MakeMenu();

            menu.Items.Add(MakeItem("💬 打个招呼", delegate { SendCmd("greet"); }));
            menu.Items.Add(MakeItem("🫳 摸摸头", delegate { SendRaw("{\"cmd\":\"react\",\"kind\":\"click\"}"); }));

            ToolStripMenuItem acts = new ToolStripMenuItem("🎬 动作");
            for (int i = 0; i < motionItems.Length; i++)
            {
                string name = motionItems[i];
                acts.DropDownItems.Add(MakeItem(motionLabels[i], delegate { SendAction(name); }));
            }
            acts.DropDownItems.Add(new ToolStripSeparator());
            acts.DropDownItems.Add(MakeItem("回到待机", delegate { SendRaw("{\"cmd\":\"idle\"}"); }));
            menu.Items.Add(acts);

            ToolStripMenuItem exps = new ToolStripMenuItem("🎭 表情与装扮");
            exps.DropDownItems.Add(MakeItem("恢复原样", delegate { SendCmd("resetExpression"); }));
            exps.DropDownItems.Add(new ToolStripSeparator());
            for (int i = 0; i < exprItems.Length; i++)
            {
                string name = exprItems[i];
                exps.DropDownItems.Add(MakeItem(name, delegate { SendExpr(name); }));
            }
            menu.Items.Add(exps);

            menu.Items.Add(MakeItem("🎲 随机卖萌", delegate { RandomPet(); }));

            autoMenuItem = new ToolStripMenuItem("✨ 自动卖萌");
            autoMenuItem.Click += delegate
            {
                autoOn = !autoOn;
                SaveAuto();
                SendAuto();
                UpdateChecks();
            };
            menu.Items.Add(autoMenuItem);

            menu.Items.Add(MakeItem("🏠 回到右下角", delegate { BringHome(); SendCmd("home"); }));

            ToolStripMenuItem sizes = new ToolStripMenuItem("📏 大小");
            sizes.DropDownItems.Add(MakeItem("缩小 5%（Ctrl + 滚轮向下）", delegate { SetZoom(zoomPct - 5, null); }));
            sizes.DropDownItems.Add(MakeItem("放大 5%（Ctrl + 滚轮向上）", delegate { SetZoom(zoomPct + 5, null); }));
            sizes.DropDownItems.Add(new ToolStripSeparator());
            int[] presets = new int[] { 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 175, 200 };
            for (int i = 0; i < presets.Length; i++)
            {
                int p = presets[i];
                ToolStripMenuItem pi = MakeItem(p + "%", delegate { SetZoom(p, null); });
                pi.Tag = p;
                sizes.DropDownItems.Add(pi);
            }
            menu.Items.Add(sizes);

            menu.Items.Add(new ToolStripSeparator());
            menu.Items.Add(MakeItem("ℹ️ 关于大肥鱼桌宠", delegate { ShowAbout(); }));
            menu.Items.Add(MakeItem("❌ 退出", delegate { Close(); }));
        }

        private void UpdateChecks()
        {
            if (autoMenuItem != null) autoMenuItem.Checked = autoOn;
            if (menu == null) return;
            foreach (ToolStripItem top in menu.Items)
            {
                ToolStripMenuItem tm = top as ToolStripMenuItem;
                if (tm != null && tm.Text != null && tm.Text.StartsWith("📏"))
                {
                    foreach (ToolStripItem sub in tm.DropDownItems)
                    {
                        ToolStripMenuItem sm = sub as ToolStripMenuItem;
                        if (sm != null && sm.Tag is int) sm.Checked = ((int)sm.Tag) == zoomPct;
                    }
                }
            }
        }

        private void RandomPet()
        {
            Random r = new Random();
            if (r.NextDouble() < 0.7)
            {
                int i = r.Next(motionItems.Length);
                SendAction(motionItems[i]);
            }
            else
            {
                int i = r.Next(exprItems.Length);
                SendExpr(exprItems[i]);
            }
        }

        private void ShowAbout()
        {
            string credit =
                Program.AppTitle + " v" + Program.Version + "\r\n\r\n" +
                "用真实的 DS鲸鱼娘 c_0120 Live2D 模型做成的小桌宠。\r\n" +
                "7 个动作、33 个表情/装扮；点她、拖她、Ctrl+滚轮缩放。白板桌上的五只白瓷小碟可以切歌和控制网易云 / QQ 音乐。\r\n" +
                "拖文件或文件夹给她可以打开，或“吃掉”（送进回收站）；锁屏或离开桌面 5 分钟后她会暂停休眠，回来自动醒来。右键她或者托盘图标可以打开菜单。\r\n\r\n" +
                "模型：上善无形 → ZipZipPipe → 氵六青（Live2D 绑定）\r\n" +
                "模型许可：CC BY-NC-SA 4.0（署名 · 非商业 · 相同方式共享）\r\n" +
                "运行壳与界面：MIT；Live2D Cubism Core © Live2D Inc.（Redistributable Code）；WebView2 © Microsoft。\r\n" +
                "仓库：https://github.com/moyinxiaoku/whale-pet\r\n\r\n" +
                "仅供个人非商业使用。";
            MessageBox.Show(this, credit, "关于" + Program.AppTitle, MessageBoxButtons.OK, MessageBoxIcon.Information);
        }

        /* ----------------------------- music control ----------------------------- */
        private void QueueMusic(string action, string sourceArg)
        {
            if (action == "source")
            {
                string src = (sourceArg == "qq") ? "qq" : "netease";
                musicSource = src;
                SaveMusicSource();
            }
            if (musicBusy) return;
            musicBusy = true;
            string src2 = musicSource;
            SendRaw("{\"cmd\":\"musicBusy\",\"on\":true}");
            ThreadPool.QueueUserWorkItem(delegate
            {
                bool running = false, playing = false;
                string err = "";
                try
                {
                    if (src2 == "qq") RunQQMusic(action, out running, out playing, out err);
                    else RunNetEase(action, out running, out playing, out err);
                }
                catch (Exception ex) { err = ex.Message; }
                Program.Log("music " + src2 + " " + action + " running=" + running + " playing=" + playing + (err != "" ? " err=" + err : ""));
                if (closing || IsDisposed) return;
                try
                {
                    BeginInvoke((Action)delegate
                    {
                        musicBusy = false;
                        SendRaw("{\"cmd\":\"musicState\",\"source\":" + Js(src2) + ",\"running\":" + (running ? "true" : "false") +
                            ",\"playing\":" + (playing ? "true" : "false") + ",\"error\":" + Js(err) + "}");
                        if (err != "" && action != "query" && action != "source") SendNotice(err);
                    });
                }
                catch { }
            });
        }

        private static bool ProcessRunning(string name)
        {
            Process[] ps = Process.GetProcessesByName(name);
            bool any = ps.Length > 0;
            for (int i = 0; i < ps.Length; i++) { try { ps[i].Dispose(); } catch { } }
            return any;
        }

        private static bool TryLaunch(string exe, bool minimized)
        {
            try
            {
                ProcessStartInfo psi = new ProcessStartInfo();
                psi.FileName = exe;
                psi.WorkingDirectory = Path.GetDirectoryName(exe);
                psi.UseShellExecute = true;
                if (minimized) psi.WindowStyle = ProcessWindowStyle.Minimized;
                Process p = Process.Start(psi);
                if (p != null) p.Dispose();
                return true;
            }
            catch { return false; }
        }

        private static string ReadRegistryPath(string key, string valueName)
        {
            try
            {
                using (RegistryKey k = Registry.LocalMachine.OpenSubKey(key))
                {
                    if (k != null)
                    {
                        string p = k.GetValue(valueName) as string;
                        if (!string.IsNullOrEmpty(p)) return p.Trim().Trim('"');
                    }
                }
            }
            catch { }
            try
            {
                using (RegistryKey k = Registry.CurrentUser.OpenSubKey(key))
                {
                    if (k != null)
                    {
                        string p = k.GetValue(valueName) as string;
                        if (!string.IsNullOrEmpty(p)) return p.Trim().Trim('"');
                    }
                }
            }
            catch { }
            return null;
        }

        /* ------------------------------ QQ Music ------------------------------ */
        private static string FindQQExe()
        {
            string[] regs = new string[] {
                @"SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\QQMusic.exe",
                @"SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\App Paths\QQMusic.exe"
            };
            for (int i = 0; i < regs.Length; i++)
            {
                string p = ReadRegistryPath(regs[i], "");
                if (!string.IsNullOrEmpty(p) && File.Exists(p)) return p;
            }
            string[] defaults = new string[] {
                @"D:\QQMusic\QQMusic.exe",
                @"C:\Program Files (x86)\Tencent\QQMusic\QQMusic.exe",
                @"C:\Program Files\Tencent\QQMusic\QQMusic.exe"
            };
            for (int i = 0; i < defaults.Length; i++) if (File.Exists(defaults[i])) return defaults[i];
            return null;
        }

        private static Dictionary<string, object> RunQQHelper(string action, out string errOut)
        {
            errOut = "";
            string helper = Program.PrepareQQHelper();
            string ps = Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe");
            if (!File.Exists(ps)) ps = "powershell.exe";
            ProcessStartInfo psi = new ProcessStartInfo();
            psi.FileName = ps;
            psi.Arguments = "-NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -File \"" + helper + "\" " + action;
            psi.UseShellExecute = false;
            psi.CreateNoWindow = true;
            psi.RedirectStandardOutput = true;
            psi.RedirectStandardError = true;
            try
            {
                using (Process p = Process.Start(psi))
                {
                    string outText = p.StandardOutput.ReadToEnd();
                    string errText = p.StandardError.ReadToEnd();
                    if (!p.WaitForExit(8000))
                    {
                        try { p.Kill(); } catch { }
                        errOut = "QQ 音乐没有响应…";
                        return null;
                    }
                    string line = "";
                    string[] lines = outText.Split(new char[] { '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries);
                    for (int i = lines.Length - 1; i >= 0; i--)
                    {
                        if (lines[i].TrimStart().StartsWith("{")) { line = lines[i].Trim(); break; }
                    }
                    if (line == "")
                    {
                        errOut = "QQ 音乐控制脚本没有返回结果" + (errText.Trim() != "" ? ("：" + errText.Trim()) : "");
                        return null;
                    }
                    try
                    {
                        return new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(line);
                    }
                    catch (Exception ex)
                    {
                        errOut = "无法读取 QQ 音乐状态：" + ex.Message;
                        return null;
                    }
                }
            }
            catch (Exception ex) { errOut = "QQ 音乐控制脚本启动失败：" + ex.Message; return null; }
        }

        private static string FieldString(Dictionary<string, object> d, string key)
        {
            object v;
            if (d != null && d.TryGetValue(key, out v) && v != null) return v.ToString();
            return "";
        }

        private static bool FieldBool(Dictionary<string, object> d, string key)
        {
            object v;
            if (d != null && d.TryGetValue(key, out v) && v is bool) return (bool)v;
            return false;
        }

        private void RunQQMusic(string action, out bool running, out bool playing, out string err)
        {
            running = false; playing = false; err = "";
            string herr;
            Dictionary<string, object> d = RunQQHelper("status", out herr);
            if (d == null) { err = herr; return; }
            MusicWindowGuard guard = null;
            try
            {
                string helperErr = FieldString(d, "error");
                if (helperErr == "not_running")
                {
                    if (action == "query" || action == "source") return;
                    string exe = FindQQExe();
                    if (exe == null) { err = "还没找到 QQ 音乐，先把它打开吧～"; return; }
                    // 冷启动也保持最小化：先起守卫再启动，避免启动画面/主窗口抢到前台。
                    guard = new MusicWindowGuard("QQMusic", "TXGuiFoundation", "桌面歌词", true, true);
                    if (!TryLaunch(exe, true)) { err = "没能打开 QQ 音乐…"; return; }
                    bool ready = false;
                    for (int i = 0; i < 24; i++)
                    {
                        Thread.Sleep(500);
                        d = RunQQHelper("status", out herr);
                        if (d != null && FieldString(d, "error") != "not_running") { ready = true; break; }
                    }
                    if (!ready) { err = "QQ 音乐还在启动，稍等一下再点吧～"; return; }
                    running = true;
                    if (action == "toggle") action = "play";
                }
                else if (helperErr != "")
                {
                    err = "QQ 音乐：" + helperErr;
                    return;
                }
                else
                {
                    running = true;
                }
                if (action == "query" || action == "source")
                {
                    playing = FieldBool(d, "playing");
                    return;
                }
                if (guard == null)
                {
                    IntPtr qh = FindMainWindow("QQMusic", "TXGuiFoundation", "桌面歌词");
                    bool wasIconic = qh != IntPtr.Zero && IsIconic(qh);
                    guard = new MusicWindowGuard("QQMusic", "TXGuiFoundation", "桌面歌词", wasIconic, true);
                }
                bool beforePlaying = FieldBool(d, "playing");
                if (action == "toggle") action = beforePlaying ? "pause" : "play";
                string herr2;
                Dictionary<string, object> r = RunQQHelper(action, out herr2);
                if (r == null) { err = herr2; return; }
                string rerr = FieldString(r, "error");
                bool ok = FieldBool(r, "ok");
                playing = FieldBool(r, "playing");
                running = rerr != "not_running";
                // QQ updates its SMTC status a little while after a skip; poll briefly so
                // the UI does not flip to "paused" while the new track is already starting.
                if (ok)
                {
                    bool wantPlaying = (action == "play") || ((action == "next" || action == "prev") && beforePlaying);
                    bool wantPaused = (action == "pause");
                    for (int i = 0; i < 4 && ((wantPlaying && !playing) || (wantPaused && playing)); i++)
                    {
                        Thread.Sleep(250);
                        string he;
                        Dictionary<string, object> sd = RunQQHelper("status", out he);
                        if (sd == null) break;
                        playing = FieldBool(sd, "playing");
                    }
                }
                if (!ok)
                {
                    if (rerr != "" && rerr != "not_running") err = "QQ 音乐：" + rerr;
                    else err = "QQ 音乐没有响应，稍后再试试吧～";
                }
                Thread.Sleep(350);
            }
            finally
            {
                if (guard != null) guard.Dispose();
            }
        }

        /* ----------------------------- NetEase Music ----------------------------- */
        private static string FindNetEaseExe()
        {
            string found = null;
            Process[] ps = Process.GetProcessesByName("cloudmusic");
            for (int i = 0; i < ps.Length; i++)
            {
                try
                {
                    if (found == null)
                    {
                        string p = ps[i].MainModule.FileName;
                        if (File.Exists(p)) found = p;
                    }
                }
                catch { }
                try { ps[i].Dispose(); } catch { }
            }
            if (found != null) return found;
            try
            {
                using (RegistryKey k = Registry.ClassesRoot.OpenSubKey(@"orpheus\shell\open\command"))
                {
                    string cmd = k != null ? k.GetValue("") as string : null;
                    if (!string.IsNullOrEmpty(cmd))
                    {
                        cmd = cmd.Trim();
                        string p = "";
                        if (cmd.StartsWith("\""))
                        {
                            int end = cmd.IndexOf('"', 1);
                            if (end > 1) p = cmd.Substring(1, end - 1);
                        }
                        else
                        {
                            int end = cmd.IndexOf(".exe", StringComparison.OrdinalIgnoreCase);
                            if (end > 0) p = cmd.Substring(0, end + 4);
                        }
                        if (p != "" && File.Exists(p)) return p;
                    }
                }
            }
            catch { }
            string[] defaults = new string[] {
                @"D:\CloudMusic\cloudmusic.exe",
                @"C:\Program Files (x86)\Netease\CloudMusic\cloudmusic.exe",
                @"C:\Program Files\Netease\CloudMusic\cloudmusic.exe"
            };
            for (int i = 0; i < defaults.Length; i++) if (File.Exists(defaults[i])) return defaults[i];
            return null;
        }

        private static byte[] DecodeElog(byte[] enc, int offset, int count)
        {
            byte[] dec = new byte[count];
            for (int i = 0; i < count; i++)
            {
                int b = enc[offset + i];
                int high = b >> 4;
                int low = b & 15;
                int hexv = (high ^ ((low + 8) & 15)) & 15;
                dec[i] = (byte)(((hexv << 4) | ((b >> 6) << 2) | ((~high) & 3)) & 255);
            }
            return dec;
        }

        private static int LastIndexOfBytes(byte[] hay, byte[] needle, int start)
        {
            if (needle.Length == 0) return -1;
            if (start > hay.Length - needle.Length) start = hay.Length - needle.Length;
            for (int i = start; i >= 0; i--)
            {
                int j = 0;
                while (j < needle.Length && hay[i + j] == needle[j]) j++;
                if (j == needle.Length) return i;
            }
            return -1;
        }

        private static int IndexOfBytes(byte[] hay, byte[] needle, int start, int end)
        {
            if (needle.Length == 0) return -1;
            if (start < 0) start = 0;
            int limit = Math.Min(end, hay.Length) - needle.Length;
            for (int i = start; i <= limit; i++)
            {
                int j = 0;
                while (j < needle.Length && hay[i + j] == needle[j]) j++;
                if (j == needle.Length) return i;
            }
            return -1;
        }

        // The client log keeps the latest native play state (1 playing / 2 paused)
        // and a bookkeeping "onPlayEnd" line for both natural endings and song switches.
        private static bool ReadNetEasePlaying()
        {
            try
            {
                string path = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "NetEase", "CloudMusic", "cloudmusic.elog");
                if (!File.Exists(path)) return false;
                const int Tail = 786432;
                byte[] enc;
                using (FileStream fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                {
                    int take = (int)Math.Min(Tail, fs.Length);
                    enc = new byte[take];
                    fs.Seek(-take, SeekOrigin.End);
                    int off = 0;
                    while (off < take)
                    {
                        int n = fs.Read(enc, off, take - off);
                        if (n <= 0) break;
                        off += n;
                    }
                    if (off < take) Array.Resize(ref enc, off);
                }
                byte[] dec = DecodeElog(enc, 0, enc.Length);
                byte[] patNative = Encoding.UTF8.GetBytes("native播放state");
                byte[] patEnd = Encoding.UTF8.GetBytes("onPlayEnd handle reason");
                byte[] patReasonEnd = Encoding.UTF8.GetBytes("\"reason\":\"end\"");
                int ni = LastIndexOfBytes(dec, patNative, dec.Length - 1);
                int ei = LastIndexOfBytes(dec, patEnd, dec.Length - 1);
                if (ei > ni)
                {
                    int re = IndexOfBytes(dec, patReasonEnd, ei, Math.Min(dec.Length, ei + 300));
                    if (re >= 0) return false;
                    // A "call" reason is a track switch; the previous native state still applies
                    // until the new track logs its own state.
                }
                if (ni < 0) return false;
                int p = ni + patNative.Length;
                int limit = Math.Min(dec.Length, p + 80);
                while (p < limit && !(dec[p] >= (byte)'0' && dec[p] <= (byte)'9')) p++;
                if (p >= limit) return false;
                int val = 0;
                while (p < limit && dec[p] >= (byte)'0' && dec[p] <= (byte)'9')
                {
                    val = val * 10 + (dec[p] - (byte)'0');
                    p++;
                }
                return val == 1;
            }
            catch { return false; }
        }

        private static void SendNetEaseCmd(string exe, string cmd)
        {
            try
            {
                string json = "{\"cmd\":\"" + cmd + "\"}";
                string b64 = Convert.ToBase64String(Encoding.UTF8.GetBytes(json));
                ProcessStartInfo psi = new ProcessStartInfo();
                psi.FileName = exe;
                psi.Arguments = "--webcmd=orpheus://" + b64;
                psi.WorkingDirectory = Path.GetDirectoryName(exe);
                psi.UseShellExecute = false;
                psi.CreateNoWindow = true;
                psi.WindowStyle = ProcessWindowStyle.Hidden;
                Process p = Process.Start(psi);
                if (p != null)
                {
                    try { p.WaitForExit(1500); } catch { }
                    try { p.Dispose(); } catch { }
                }
            }
            catch { }
        }

        // 找音乐客户端的顶层主窗口。QQ 音乐的可见窗口里还有“桌面歌词”，按标题排除。
        private static IntPtr FindMainWindow(string procName, string cls, string excludeTitle)
        {
            IntPtr found = IntPtr.Zero;
            try
            {
                HashSet<uint> pids = new HashSet<uint>();
                Process[] ps = Process.GetProcessesByName(procName);
                for (int i = 0; i < ps.Length; i++)
                {
                    try { pids.Add((uint)ps[i].Id); } catch { }
                    try { ps[i].Dispose(); } catch { }
                }
                if (pids.Count == 0) return IntPtr.Zero;
                EnumWindows(delegate(IntPtr h, IntPtr l)
                {
                    if (!IsWindowVisible(h)) return true;
                    uint pid;
                    GetWindowThreadProcessId(h, out pid);
                    if (!pids.Contains(pid)) return true;
                    StringBuilder sb = new StringBuilder(128);
                    GetClassName(h, sb, sb.Capacity);
                    if (sb.ToString() != cls) return true;
                    if (excludeTitle != null)
                    {
                        StringBuilder tb = new StringBuilder(256);
                        GetWindowText(h, tb, tb.Capacity);
                        if (tb.ToString().IndexOf(excludeTitle, StringComparison.Ordinal) >= 0) return true;
                    }
                    found = h;
                    return false;
                }, IntPtr.Zero);
            }
            catch { }
            return found;
        }

        private static void RestoreForeground(IntPtr target)
        {
            if (target == IntPtr.Zero || GetForegroundWindow() == target) return;
            try
            {
                uint pid1 = 0, pid2 = 0;
                IntPtr cur = GetForegroundWindow();
                uint ourTid = GetCurrentThreadId();
                uint curTid = cur != IntPtr.Zero ? GetWindowThreadProcessId(cur, out pid1) : 0;
                uint targetTid = GetWindowThreadProcessId(target, out pid2);
                bool a1 = curTid != 0 && curTid != ourTid && AttachThreadInput(ourTid, curTid, true);
                bool a2 = targetTid != 0 && targetTid != ourTid && AttachThreadInput(ourTid, targetTid, true);
                BringWindowToTop(target);
                SetForegroundWindow(target);
                if (a2) AttachThreadInput(ourTid, targetTid, false);
                if (a1) AttachThreadInput(ourTid, curTid, false);
            }
            catch { }
        }

        // 音乐命令期间在后台持续看守：网易云的 --webcmd 会把最小化的主窗口重新显示并抢前台；
        // 这里在窗口露头的瞬间（约 30ms 轮询）把它按回最小化，再把前台还给操作前的窗口。
        // 原本就正常显示的音乐窗口不强制最小化，只在它抢焦点时还原前台。
        private sealed class MusicWindowGuard : IDisposable
        {
            private readonly string procName;
            private readonly string cls;
            private readonly string excludeTitle;
            private readonly bool keepMinimized;
            private readonly IntPtr prevFg;
            private volatile bool stop;
            private Thread worker;

            public MusicWindowGuard(string procName, string cls, string excludeTitle, bool keepMinimized, bool restoreFocus)
            {
                this.procName = procName;
                this.cls = cls;
                this.excludeTitle = excludeTitle;
                this.keepMinimized = keepMinimized;
                this.prevFg = restoreFocus ? GetForegroundWindow() : IntPtr.Zero;
                this.stop = false;
                this.worker = new Thread(this.Watch);
                this.worker.IsBackground = true;
                this.worker.Start();
            }

            private void Watch()
            {
                while (!stop)
                {
                    try
                    {
                        IntPtr hwnd = FindMainWindow(procName, cls, excludeTitle);
                        if (hwnd != IntPtr.Zero)
                        {
                            IntPtr fg = GetForegroundWindow();
                            if (keepMinimized)
                            {
                                if (!IsIconic(hwnd))
                                {
                                    bool stole = (fg == hwnd);
                                    ShowWindow(hwnd, 7); // SW_SHOWMINNOACTIVE：最小化但不激活
                                    if (stole && prevFg != IntPtr.Zero) RestoreForeground(prevFg);
                                }
                                else if (fg == hwnd && prevFg != IntPtr.Zero)
                                {
                                    RestoreForeground(prevFg);
                                }
                            }
                            else if (fg == hwnd && prevFg != IntPtr.Zero)
                            {
                                RestoreForeground(prevFg);
                            }
                        }
                    }
                    catch { }
                    Thread.Sleep(30);
                }
            }

            public void Dispose()
            {
                stop = true;
                try { if (worker != null) worker.Join(600); } catch { }
                worker = null;
            }
        }

        private void RunNetEase(string action, out bool running, out bool playing, out string err)
        {
            err = "";
            string exe = FindNetEaseExe();
            running = ProcessRunning("cloudmusic");
            playing = false;
            MusicWindowGuard guard = null;
            try
            {
                if (action == "query" || action == "source")
                {
                    if (running) playing = ReadNetEasePlaying();
                    return;
                }
                if (exe == null)
                {
                    err = running ? "找不到网易云音乐的程序位置…" : "还没找到网易云音乐，先把它打开吧～";
                    return;
                }
                if (!running)
                {
                    // 冷启动：先起看守再启动，让它以最小化方式出现，再发命令。
                    guard = new MusicWindowGuard("cloudmusic", "OrpheusBrowserHost", null, true, true);
                    if (!TryLaunch(exe, true)) { err = "没能打开网易云音乐…"; return; }
                    bool up = false;
                    for (int i = 0; i < 24; i++)
                    {
                        Thread.Sleep(500);
                        if (ProcessRunning("cloudmusic")) { up = true; break; }
                    }
                    if (!up) { err = "网易云音乐还在启动，稍等一下再点吧～"; return; }
                    Thread.Sleep(2500);
                    running = true;
                    if (action == "toggle")
                    {
                        SendNetEaseCmd(exe, "resume");
                        Thread.Sleep(700);
                        playing = ReadNetEasePlaying();
                    }
                    else
                    {
                        SendNetEaseCmd(exe, action == "prev" ? "previous" : "next");
                        Thread.Sleep(900);
                        playing = ReadNetEasePlaying();
                    }
                    Thread.Sleep(700);
                    return;
                }
                running = true;
                IntPtr hwnd = FindMainWindow("cloudmusic", "OrpheusBrowserHost", null);
                bool wasIconic = hwnd != IntPtr.Zero && IsIconic(hwnd);
                guard = new MusicWindowGuard("cloudmusic", "OrpheusBrowserHost", null, wasIconic, true);
                if (action == "toggle")
                {
                    bool was = ReadNetEasePlaying();
                    SendNetEaseCmd(exe, was ? "pause" : "resume");
                    bool expected = !was;
                    bool got = was;
                    for (int i = 0; i < 24; i++)
                    {
                        Thread.Sleep(250);
                        got = ReadNetEasePlaying();
                        if (got == expected) break;
                    }
                    playing = got;
                    Thread.Sleep(700);
                }
                else if (action == "prev" || action == "next")
                {
                    SendNetEaseCmd(exe, action == "prev" ? "previous" : "next");
                    Thread.Sleep(900);
                    playing = ReadNetEasePlaying();
                    Thread.Sleep(600);
                }
            }
            finally
            {
                if (guard != null) guard.Dispose();
            }
        }

        /* --------------------------- file drag & drop --------------------------- */
        private static string[] GetFilesFromDrag(DragEventArgs e)
        {
            try
            {
                if (!e.Data.GetDataPresent(DataFormats.FileDrop)) return null;
                string[] paths = e.Data.GetData(DataFormats.FileDrop) as string[];
                if (paths == null) return null;
                List<string> files = new List<string>();
                foreach (string p in paths) { try { if (File.Exists(p) || Directory.Exists(p)) files.Add(p); } catch { } }
                return files.ToArray();
            }
            catch { return null; }
        }
        private void DragEnterHandler(object sender, DragEventArgs e)
        {
            Program.Log("dragenter");
            string[] files = GetFilesFromDrag(e);
            if (files != null && files.Length > 0)
            {
                e.Effect = DragDropEffects.Copy;
                SendRaw("{\"cmd\":\"dropHover\",\"on\":true}");
            }
            else e.Effect = DragDropEffects.None;
        }
        private void DragOverHandler(object sender, DragEventArgs e)
        {
            string[] files = GetFilesFromDrag(e);
            e.Effect = (files != null && files.Length > 0) ? DragDropEffects.Copy : DragDropEffects.None;
        }
        private void DragLeaveHandler(object sender, EventArgs e)
        {
            SendRaw("{\"cmd\":\"dropHover\",\"on\":false}");
        }
        private void DragDropHandler(object sender, DragEventArgs e)
        {
            Program.Log("dragdrop");
            SendRaw("{\"cmd\":\"dropHover\",\"on\":false}");
            string[] files = GetFilesFromDrag(e);
            if (files == null || files.Length == 0)
            {
                SendNotice("拖文件或文件夹给我吧～");
                return;
            }
            ShowDropMenu(files);
        }

        private void ShowDropMenu(string[] files)
        {
            if (dropMenu != null) { try { dropMenu.Hide(); } catch { } dropMenu = null; }
            ContextMenuStrip menu = MakeMenu();
            string countText;
            if (files.Length > 1)
            {
                int dirs = 0;
                foreach (string p in files) { try { if (Directory.Exists(p)) dirs++; } catch { } }
                string noun = dirs == 0 ? "文件" : (dirs == files.Length ? "文件夹" : "文件和文件夹");
                countText = "这 " + files.Length + " 个" + noun;
            }
            else countText = "「" + ShortName(AggregateName(files)) + "」";
            menu.Items.Add(MakeItem("📂 打开 " + countText, delegate { Program.Log("drop menu: open"); menu.Hide(); OpenFilesAsync(files); }));
            menu.Items.Add(MakeItem("🗜️ 压缩文件", delegate { Program.Log("drop menu: compress"); menu.Hide(); CompressFilesAsync(files); }));
            menu.Items.Add(MakeItem("🍚 删除 " + countText + "（送进回收站，喂大肥鱼）", delegate { Program.Log("drop menu: delete"); menu.Hide(); DeleteFilesAsync(files); }));
            // Never dispose a ToolStripDropDown synchronously from its own
            // Closed event: WinForms is still unwinding the item click and
            // would touch the disposed menu. Defer disposal until after it.
            menu.Closed += delegate
            {
                if (ReferenceEquals(dropMenu, menu)) dropMenu = null;
                try
                {
                    BeginInvoke((Action)delegate { try { menu.Dispose(); } catch { } });
                }
                catch { try { menu.Dispose(); } catch { } }
            };
            dropMenu = menu;
            // Clamp the menu to the working area: at the pet's usual spot near
            // the right edge a raw Show(Cursor.Position) would open off-screen.
            Point pt = Cursor.Position;
            Rectangle wa = Screen.FromPoint(pt).WorkingArea;
            Size sz = menu.PreferredSize;
            int mx = Math.Max(wa.Left + 8, Math.Min(pt.X, wa.Right - sz.Width - 8));
            int my = Math.Max(wa.Top + 8, Math.Min(pt.Y, wa.Bottom - sz.Height - 8));
            Program.Log("drop menu at " + mx + "," + my + " size=" + sz.Width + "x" + sz.Height);
            menu.Show(new Point(mx, my));
        }
        private static string AggregateName(string[] files)
        {
            if (files.Length == 1) return Path.GetFileName(files[0]);
            return Path.GetFileName(files[0]) + " 等";
        }
        private static string ShortName(string name)
        {
            if (string.IsNullOrEmpty(name)) return "文件";
            return name.Length > 14 ? (name.Substring(0, 7) + "…" + name.Substring(name.Length - 5)) : name;
        }

        private void OpenFilesAsync(string[] files)
        {
            string first = Path.GetFileName(files[0]);
            Program.Log("open start n=" + files.Length);
            ThreadPool.QueueUserWorkItem(delegate
            {
                int ok = 0, failed = 0;
                string err = "";
                for (int i = 0; i < files.Length; i++)
                {
                    string f = files[i];
                    try
                    {
                        if (!File.Exists(f) && !Directory.Exists(f)) { failed++; if (err == "") err = "文件或文件夹已经不见啦"; continue; }
                        ProcessStartInfo psi = new ProcessStartInfo();
                        psi.FileName = f;
                        psi.UseShellExecute = true;
                        Process.Start(psi);
                        ok++;
                    }
                    catch (Exception ex)
                    {
                        failed++;
                        if (err == "") err = ex.Message;
                    }
                }
                string msg = "";
                if (ok == 0) msg = "打不开这个呢…" + (err != "" ? ("（" + err + "）") : "");
                else if (failed > 0) msg = "有 " + failed + " 个没打开…";
                Program.Log("open done ok=" + ok + " failed=" + failed + " err=" + err);
                PostOpenResult(ok > 0, ok, msg);
            });
        }
        private void PostOpenResult(bool ok, int count, string msg)
        {
            if (closing || IsDisposed) return;
            try
            {
                BeginInvoke((Action)delegate
                {
                    SendRaw("{\"cmd\":\"openResult\",\"ok\":" + (ok ? "true" : "false") + ",\"count\":" + count + ",\"msg\":" + Js(msg) + "}");
                });
            }
            catch { }
        }

        private static bool IsLowIntegrity()
        {
            IntPtr token = IntPtr.Zero;
            IntPtr buf = IntPtr.Zero;
            try
            {
                if (!OpenProcessToken(GetCurrentProcess(), 0x0008, out token)) return false;
                int len = 0;
                GetTokenInformation(token, 25, IntPtr.Zero, 0, out len);
                if (len <= 0) return false;
                buf = Marshal.AllocHGlobal(len);
                if (!GetTokenInformation(token, 25, buf, len, out len)) return false;
                IntPtr sid = Marshal.ReadIntPtr(buf);
                byte count = Marshal.ReadByte(GetSidSubAuthorityCount(sid));
                if (count == 0) return false;
                IntPtr sub = GetSidSubAuthority(sid, (uint)(count - 1));
                int rid = Marshal.ReadInt32(sub);
                return rid < 0x2000;
            }
            catch { return false; }
            finally
            {
                if (buf != IntPtr.Zero) Marshal.FreeHGlobal(buf);
                if (token != IntPtr.Zero) CloseHandle(token);
            }
        }

        private void DeleteFilesAsync(string[] files)
        {
            string first = Path.GetFileName(files[0]);
            Program.Log("delete start n=" + files.Length);
            if (IsLowIntegrity())
            {
                SendNotice("我现在待在一个受限的文件夹里，没法把东西放进回收站…先把我装到普通目录吧！");
                return;
            }
            ThreadPool.QueueUserWorkItem(delegate
            {
                int count = 0, failed = 0;
                string err = "";
                try
                {
                    // Recycle Bin only. Microsoft.VisualBasic.FileIO handles the shell
                    // delete operation (with undo) from a normal-integrity process;
                    // SHFileOperation would permanently delete when launched from a
                    // low-integrity folder such as D:\Doubao.
                    for (int i = 0; i < files.Length; i++)
                    {
                        string f = files[i];
                        try
                        {
                            bool isDir = Directory.Exists(f);
                            if (!isDir && !File.Exists(f)) { failed++; continue; }
                            if (isDir)
                                FileSystem.DeleteDirectory(f, UIOption.OnlyErrorDialogs, RecycleOption.SendToRecycleBin, UICancelOption.DoNothing);
                            else
                                FileSystem.DeleteFile(f, UIOption.OnlyErrorDialogs, RecycleOption.SendToRecycleBin, UICancelOption.DoNothing);
                            if (File.Exists(f) || Directory.Exists(f)) failed++;
                            else count++;
                        }
                        catch (Exception ex)
                        {
                            failed++;
                            if (err == "") err = ex.Message;
                        }
                    }
                }
                catch (Exception ex)
                {
                    err = ex.Message;
                }
                if (count == 0) failed = files.Length;
                else failed = files.Length - count;
                string msg = "";
                if (count == 0) msg = "这个东西我吃不动诶…" + (err != "" ? ("（" + err + "）") : "");
                bool ok = count > 0;
                Program.Log("delete done count=" + count + " failed=" + failed + " err=" + err);
                if (closing || IsDisposed) return;
                try
                {
                    BeginInvoke((Action)delegate
                    {
                        SendRaw("{\"cmd\":\"deleteResult\",\"ok\":" + (ok ? "true" : "false") + ",\"count\":" + count +
                            ",\"first\":" + Js(first) + ",\"fails\":" + failed + ",\"msg\":" + Js(msg) + "}");
                    });
                }
                catch { }
            });
        }

        /* ------------------------- ZIP compression (v1.5.2) ------------------------- */
        private void CompressFilesAsync(string[] files)
        {
            if (files == null || files.Length == 0) return;
            string[] items = new string[files.Length];
            Array.Copy(files, items, files.Length);
            Program.Log("compress start n=" + items.Length);
            SendRaw("{\"cmd\":\"compressStart\",\"count\":" + items.Length + "}");
            ThreadPool.QueueUserWorkItem(delegate
            {
                bool ok = false;
                int count = 0;
                long sourceBytes = 0;
                long zipBytes = 0;
                string archivePath = "";
                string err = "";
                Stopwatch sw = Stopwatch.StartNew();
                try
                {
                    archivePath = CreateZipArchive(items, out count, out sourceBytes);
                    ok = true;
                    try { zipBytes = new FileInfo(archivePath).Length; } catch { }
                }
                catch (Exception ex)
                {
                    err = FriendlyZipError(ex);
                }
                sw.Stop();
                Program.Log("compress done ok=" + ok + " files=" + count + " src=" + sourceBytes + " zip=" + zipBytes + " ms=" + sw.ElapsedMilliseconds + " path=" + archivePath + " err=" + err);
                if (closing || IsDisposed) return;
                try
                {
                    BeginInvoke((Action)delegate
                    {
                        SendRaw("{\"cmd\":\"compressResult\",\"ok\":" + (ok ? "true" : "false") + ",\"count\":" + count +
                            ",\"bytes\":" + zipBytes + ",\"sourceBytes\":" + sourceBytes + ",\"name\":" + Js(Path.GetFileName(archivePath)) +
                            ",\"path\":" + Js(archivePath) + ",\"ms\":" + sw.ElapsedMilliseconds + ",\"msg\":" + Js(err) + "}");
                    });
                }
                catch { }
            });
        }

        private static string CreateZipArchive(string[] items, out int fileCount, out long sourceBytes)
        {
            fileCount = 0;
            sourceBytes = 0;
            List<string> sources = new List<string>();
            for (int i = 0; i < items.Length; i++)
            {
                string p = items[i];
                if (string.IsNullOrEmpty(p)) continue;
                try { if (File.Exists(p) || Directory.Exists(p)) sources.Add(p); } catch { }
            }
            if (sources.Count == 0) throw new FileNotFoundException("文件或文件夹已经不见啦");

            string first = sources[0];
            string baseDir = Path.GetDirectoryName(first);
            if (string.IsNullOrEmpty(baseDir)) baseDir = Environment.CurrentDirectory;
            bool firstIsDir = Directory.Exists(first);
            string baseName = firstIsDir ? new DirectoryInfo(first).Name : Path.GetFileNameWithoutExtension(first);
            if (string.IsNullOrEmpty(baseName)) baseName = Path.GetFileName(first);
            baseName = SafeZipBaseName(baseName);
            string zipPath = NextZipPath(baseDir, baseName);

            FileStream fs = null;
            ZipArchive archive = null;
            try
            {
                fs = new FileStream(zipPath, FileMode.CreateNew, FileAccess.ReadWrite, FileShare.None);
                archive = new ZipArchive(fs, ZipArchiveMode.Create, false, Encoding.UTF8);
                HashSet<string> rootNames = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                HashSet<string> entryNames = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                for (int i = 0; i < sources.Count; i++)
                {
                    string src = sources[i];
                    bool isDir = Directory.Exists(src);
                    string rawTop;
                    if (isDir)
                    {
                        string trimmed = src.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
                        rawTop = Path.GetFileName(trimmed);
                    }
                    else
                    {
                        rawTop = Path.GetFileName(src);
                    }
                    if (string.IsNullOrEmpty(rawTop)) rawTop = "压缩文件";
                    string top = UniqueRootName(rootNames, rawTop);
                    if (isDir)
                    {
                        AddDirectoryEntries(archive, src, top, zipPath, entryNames, ref fileCount, ref sourceBytes);
                    }
                    else
                    {
                        string entryName = top;
                        if (!entryNames.Add(entryName)) entryName = UniqueEntryName(entryNames, entryName);
                        FileInfo fi = new FileInfo(src);
                        archive.CreateEntryFromFile(src, entryName, CompressionLevel.Optimal);
                        fileCount++;
                        sourceBytes += fi.Length;
                    }
                }
                archive.Dispose();
                archive = null;
                fs.Dispose();
                fs = null;
                return zipPath;
            }
            catch
            {
                if (archive != null) { try { archive.Dispose(); } catch { } }
                if (fs != null) { try { fs.Dispose(); } catch { } }
                try { if (File.Exists(zipPath)) File.Delete(zipPath); } catch { }
                throw;
            }
        }

        private static void AddDirectoryEntries(ZipArchive archive, string rootPath, string rootName, string zipPath,
            HashSet<string> entryNames, ref int fileCount, ref long sourceBytes)
        {
            string rootFull = Path.GetFullPath(rootPath);
            string rootTrim = rootFull.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
            string rootEntry = rootName + "/";
            if (entryNames.Add(rootEntry)) archive.CreateEntry(rootEntry);

            Stack<string> pending = new Stack<string>();
            pending.Push(rootFull);
            while (pending.Count > 0)
            {
                string dir = pending.Pop();
                string relDir = dir.Length > rootTrim.Length
                    ? dir.Substring(rootTrim.Length).TrimStart(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar)
                    : "";
                relDir = relDir.Replace('\\', '/');

                string[] dirs;
                try { dirs = Directory.GetDirectories(dir); }
                catch (Exception ex) { throw new IOException("打不开文件夹：" + dir, ex); }
                Array.Sort(dirs, StringComparer.OrdinalIgnoreCase);
                for (int i = 0; i < dirs.Length; i++)
                {
                    string sub = dirs[i];
                    bool isLink = false;
                    try { isLink = (File.GetAttributes(sub) & FileAttributes.ReparsePoint) != 0; } catch { }
                    string subName = Path.GetFileName(sub);
                    string rel = relDir.Length == 0 ? subName : relDir + "/" + subName;
                    string entry = rootName + "/" + rel + "/";
                    if (entryNames.Add(entry)) archive.CreateEntry(entry);
                    if (!isLink) pending.Push(sub);
                }

                string[] files;
                try { files = Directory.GetFiles(dir); }
                catch (Exception ex) { throw new IOException("打不开文件夹：" + dir, ex); }
                Array.Sort(files, StringComparer.OrdinalIgnoreCase);
                for (int i = 0; i < files.Length; i++)
                {
                    string full = Path.GetFullPath(files[i]);
                    if (string.Equals(full, zipPath, StringComparison.OrdinalIgnoreCase)) continue;
                    string fname = Path.GetFileName(files[i]);
                    string rel = relDir.Length == 0 ? fname : relDir + "/" + fname;
                    string entry = rootName + "/" + rel;
                    if (!entryNames.Add(entry)) entry = UniqueEntryName(entryNames, entry);
                    FileInfo fi = new FileInfo(full);
                    archive.CreateEntryFromFile(full, entry, CompressionLevel.Optimal);
                    fileCount++;
                    sourceBytes += fi.Length;
                }
            }
        }

        private static string SafeZipBaseName(string name)
        {
            if (string.IsNullOrEmpty(name)) return "压缩文件";
            char[] bad = Path.GetInvalidFileNameChars();
            StringBuilder sb = new StringBuilder(name.Length);
            for (int i = 0; i < name.Length; i++)
            {
                char c = name[i];
                sb.Append(Array.IndexOf(bad, c) >= 0 ? '_' : c);
            }
            string s = sb.ToString().Trim().TrimEnd('.', ' ');
            return s.Length == 0 ? "压缩文件" : s;
        }

        private static string FriendlyZipError(Exception ex)
        {
            if (ex is UnauthorizedAccessException) return "没有权限把压缩包写到这里";
            if (ex is PathTooLongException) return "路径太长啦";
            if (ex is FileNotFoundException || ex is DirectoryNotFoundException) return "文件或文件夹已经不见啦";
            string m = ex.Message ?? "";
            if (m.IndexOf("正由另一进程使用", StringComparison.Ordinal) >= 0 ||
                m.IndexOf("being used by another process", StringComparison.OrdinalIgnoreCase) >= 0)
                return "有文件正在被其他程序使用";
            if (m.IndexOf("拒绝访问", StringComparison.Ordinal) >= 0 ||
                m.IndexOf("Access is denied", StringComparison.OrdinalIgnoreCase) >= 0)
                return "没有权限写入压缩包";
            if (m.StartsWith("打不开文件夹", StringComparison.Ordinal)) return "有文件夹打不开";
            if (m.Length > 36) m = m.Substring(0, 36) + "…";
            return m;
        }

        private static string NextZipPath(string dir, string baseName)
        {
            string candidate = Path.Combine(dir, baseName + ".zip");
            int n = 2;
            while (File.Exists(candidate) || Directory.Exists(candidate))
            {
                candidate = Path.Combine(dir, baseName + " (" + n + ").zip");
                n++;
            }
            return candidate;
        }

        private static string UniqueRootName(HashSet<string> used, string name)
        {
            string candidate = name;
            int n = 2;
            while (used.Contains(candidate.ToLowerInvariant()))
            {
                string ext = Path.GetExtension(name);
                candidate = name.Substring(0, name.Length - ext.Length) + " (" + n + ")" + ext;
                n++;
            }
            used.Add(candidate.ToLowerInvariant());
            return candidate;
        }

        private static string UniqueEntryName(HashSet<string> used, string name)
        {
            int dot = name.LastIndexOf('.');
            int slash = name.LastIndexOf('/');
            string stem = dot > slash + 1 ? name.Substring(0, dot) : name;
            string ext = dot > slash + 1 ? name.Substring(dot) : "";
            int n = 2;
            while (true)
            {
                string candidate = stem + " (" + n + ")" + ext;
                if (used.Add(candidate)) return candidate;
                n++;
            }
        }
    }

}
