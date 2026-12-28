// 大肥鱼桌宠 v1.3.0 host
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
        internal const string Version = "1.3.0";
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
        private const int BaseW = 400, BaseH = 468, BaseX = 400, BaseY = 468;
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

            dragTimer = new System.Windows.Forms.Timer();
            dragTimer.Interval = 15;
            dragTimer.Tick += delegate { OnDragTick(); };

            BuildMenu();
            tray = new NotifyIcon();
            if (icon != null) tray.Icon = icon;
            tray.Text = Program.AppTitle;
            tray.ContextMenuStrip = menu;
            tray.Visible = true;
            tray.MouseClick += delegate(object s, MouseEventArgs e)
            {
                if (e.Button == MouseButtons.Left) SendCmd("greet");
                else if (e.Button == MouseButtons.Right) { UpdateChecks(); menu.Show(Cursor.Position); }
            };
            menu.Opening += delegate { UpdateChecks(); };

            Shown += async delegate { await InitWeb(); };
            FormClosing += delegate(object s, FormClosingEventArgs e)
            {
                closing = true;
                StopDrag();
                if (tray != null) { tray.Visible = false; tray.Dispose(); tray = null; }
                try { if (core != null) core.WebMessageReceived -= OnWebMessage; } catch { }
            };
            FormClosed += delegate
            {
                try { icon.Dispose(); } catch { }
                try { if (controller != null) controller.Close(); } catch { }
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

        private void ComputeSize()
        {
            float s = dpi * zoomPct / 100f;
            ClientSize = new Size((int)Math.Round(BaseW * s), (int)Math.Round(BaseH * s));
        }
        private void SetInitialLocation()
        {
            Rectangle wa = Screen.PrimaryScreen.WorkingArea;
            int margin = (int)Math.Round(16 * dpi);
            Location = new Point(wa.Right - Width - margin, wa.Bottom - Height - margin);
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
            int margin = (int)Math.Round(16 * dpi);
            Location = new Point(wa.Right - Width - margin, wa.Bottom - Height - margin);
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
                    case "autoChanged":
                        // reserved for future page-driven toggles
                        break;
                }
            }
            catch (Exception ex) { Program.Log("message: " + ex.Message); }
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
            "头顶鲸", "鲸鱼放桌上", "桌面巴菲", "蛋包饭", "桌面粉魔爪", "魔爪换色", "双手比耶", "喵喵手",
            "手机换色", "深色桌布", "画笔", "橡皮", "撤回", "点菜按下", "挤番茄酱"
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
                "8 个动作、44 个表情/装扮；点她、拖她、和她说话，拖文件给她可以打开或“吃掉”（送进回收站）。\r\n" +
                "右键她或者托盘图标可以打开菜单；按住 Ctrl 滚动滚轮可以自由放大缩小。\r\n\r\n" +
                "模型：上善无形 → ZipZipPipe → 氵六青（Live2D 绑定）\r\n" +
                "模型许可：CC BY-NC-SA 4.0（署名 · 非商业 · 相同方式共享）\r\n" +
                "运行壳与界面：MIT；Live2D Cubism Core © Live2D Inc.（Redistributable Code）；WebView2 © Microsoft。\r\n" +
                "仓库：https://github.com/moyinxiaoku/whale-pet\r\n\r\n" +
                "仅供个人非商业使用。";
            MessageBox.Show(this, credit, "关于" + Program.AppTitle, MessageBoxButtons.OK, MessageBoxIcon.Information);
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
                foreach (string p in paths) { try { if (File.Exists(p)) files.Add(p); } catch { } }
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
                SendNotice("文件夹我可吃不下…拖文件给我吧～");
                return;
            }
            ShowDropMenu(files);
        }

        private void ShowDropMenu(string[] files)
        {
            if (dropMenu != null) { try { dropMenu.Hide(); } catch { } dropMenu = null; }
            ContextMenuStrip menu = MakeMenu();
            string countText = files.Length > 1 ? ("这 " + files.Length + " 个文件") : ("「" + ShortName(AggregateName(files)) + "」");
            menu.Items.Add(MakeItem("📂 打开 " + countText, delegate { Program.Log("drop menu: open"); menu.Hide(); OpenFilesAsync(files); }));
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
                        if (!File.Exists(f)) { failed++; if (err == "") err = "文件已经不见啦"; continue; }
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
                if (ok == 0) msg = "打不开这个文件呢…" + (err != "" ? ("（" + err + "）") : "");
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
                SendNotice("我现在待在一个受限的文件夹里，没法把文件放进回收站…先把我装到普通目录吧！");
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
                            if (!File.Exists(f)) { failed++; continue; }
                            FileSystem.DeleteFile(f, UIOption.OnlyErrorDialogs, RecycleOption.SendToRecycleBin, UICancelOption.DoNothing);
                            if (File.Exists(f)) failed++;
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
                if (count == 0) msg = "这个文件我吃不动诶…" + (err != "" ? ("（" + err + "）") : "");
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
    }

}
