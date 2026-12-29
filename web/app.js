/* 大肥鱼桌宠 v1.5.2 · Live2D c_0120 控制器
   模型：DS鼠控版「大肥鱼」 c_0120（CC BY-NC-SA 4.0，非商业同人）
   Cubism Core 已随 web/vendor/live2dcubismcore.min.js 本地打包，运行时不联网。 */
(function () {
  'use strict';

  var stageHost = document.getElementById('stage');
  var bubble = document.getElementById('bubble');
  var bubbleText = document.getElementById('bubbleText');
  var loading = document.getElementById('loading');
  var loadText = document.getElementById('loadText');
  var fatal = document.getElementById('fatal');
  var riceScene = document.getElementById('riceScene');
  var riceGrains = document.getElementById('riceGrains');
  var musicDeck = document.getElementById('musicDeck');

  var info = window.__info = {
    ready: false, error: null, motions: [], expressions: [],
    width: 0, height: 0, sourceW: 0, sourceH: 0, action: null, hold: null,
    eating: false, auto: true, autoFast: false, music: null, sleeping: false
  };

  window.addEventListener('error', function (e) {
    info.error = String(e.message || e);
    if (!info.ready) showFatal('加载出错了：' + info.error);
  });
  window.addEventListener('unhandledrejection', function (e) {
    info.error = 'Promise: ' + String((e.reason && e.reason.message) || e.reason);
  });

  function showFatal(msg) {
    if (!fatal) return;
    fatal.textContent = msg + '\n\n请确认已安装 Microsoft Edge WebView2 Runtime（Windows 11 通常自带），并且 web 目录完整。';
    fatal.classList.add('show');
    if (loading) loading.classList.add('hide');
  }

  /* ------------------------- 小工具 ------------------------- */
  function rand(a, b) { return a + Math.random() * (b - a); }
  function pick(arr) { return arr[Math.floor(Math.random() * arr.length)]; }
  function send(cmd, extra) {
    try {
      if (window.chrome && window.chrome.webview && window.chrome.webview.postMessage) {
        var o = { cmd: cmd };
        if (extra) for (var k in extra) if (Object.prototype.hasOwnProperty.call(extra, k)) o[k] = extra[k];
        window.chrome.webview.postMessage(JSON.stringify(o));
      }
    } catch (e) {}
  }

  /* ------------------------- 音乐控制条 ------------------------- */
  // 播放源由宿主驱动：网易云走 webcmd + elog，QQ 音乐走 SMTC 辅助脚本。
  var music = { source: 'netease', playing: false, running: false, busy: false };

  function updateMusicUI() {
    if (!musicDeck) return;
    musicDeck.classList.toggle('qq', music.source === 'qq');
    musicDeck.classList.toggle('playing', !!music.playing);
    musicDeck.classList.toggle('busy', !!music.busy);
    musicDeck.classList.toggle('offline', !music.busy && !music.running);
    var sbtns = musicDeck.querySelectorAll('.src-btn');
    for (var si = 0; si < sbtns.length; si++) {
      var on = sbtns[si].getAttribute('data-source') === music.source;
      sbtns[si].classList.toggle('on', on);
      sbtns[si].setAttribute('aria-pressed', on ? 'true' : 'false');
    }
    var pbtn = document.getElementById('musicPlay');
    if (pbtn) {
      var tip = music.playing ? '暂停' : '播放';
      pbtn.setAttribute('aria-label', tip);
      pbtn.title = tip;
    }
    var label = document.getElementById('musicLabel');
    if (label) {
      label.textContent = music.busy ? '连接中…'
        : (!music.running ? '还没打开' : (music.playing ? '正在播放' : '已暂停'));
    }
    info.music = { source: music.source, playing: !!music.playing, running: !!music.running, busy: !!music.busy };
  }

  function musicCommand(cmd, extra) {
    if (music.busy) return;
    music.busy = true;
    // 先乐观更新界面，宿主的 musicState 返回后以真实状态为准。
    if (cmd === 'musicSource' && extra && extra.id) {
      music.source = extra.id === 'qq' ? 'qq' : 'netease';
      music.playing = false;
      music.running = true;
    }
    if (cmd === 'musicToggle') music.playing = !music.playing;
    updateMusicUI();
    send(cmd, extra);
  }

  function setupMusicUI() {
    if (!musicDeck) return;
    var sbtns = musicDeck.querySelectorAll('.src-btn');
    for (var si = 0; si < sbtns.length; si++) {
      (function (btn) {
        btn.addEventListener('click', function (e) {
          e.preventDefault(); e.stopPropagation();
          var id = btn.getAttribute('data-source');
          if (id && id !== music.source) musicCommand('musicSource', { id: id });
        });
      })(sbtns[si]);
    }
    var bind = function (id, cmd) {
      var el = document.getElementById(id);
      if (el) el.addEventListener('click', function (e) {
        e.preventDefault(); e.stopPropagation();
        musicCommand(cmd);
      });
    };
    bind('musicPrev', 'musicPrev');
    bind('musicPlay', 'musicToggle');
    bind('musicNext', 'musicNext');
    updateMusicUI();
  }

  var state = {
    ready: false, app: null, model: null, core: null, idx: {}, expParams: {}, expFiles: {}, exprNames: [],
    motionNames: [], action: null, hold: null, eating: false, eatingBusyUntil: 0, sleeping: false, pausedAt: 0,
    auto: true, autoFast: false, nextAuto: 0, lastAuto: '', pointerDown: false, dragging: false,
    speechTimer: 0, reactTimer: 0, eatTimers: [], eatCount: 0, eatFirst: '', eatFails: 0,
    lastClickAt: 0, autoStarted: 0, startedAt: 0, partIdx: []
  };
  window.__petState = state;

  var PHRASES = [
    '今天也要一起加油呀～', '嘿嘿，被你抓到啦～', '摸摸头，充电完成！', '要记得喝水哦～',
    '累了就休息一下吧。', '我一直都在这里陪你呀。', '再戳我就要脸红啦！', '唔…今天吃什么好呢？',
    '别看我胖，我动作可灵活了！', '工作辛苦啦，摸摸大肥鱼～', '今天也最喜欢你啦！', '要不要一起伸个懒腰？',
    '有什么开心的事，和我说说嘛～', '大肥鱼，今天也元气满满！', '偷偷告诉你，鲸鱼也会飞哦。'
  ];
  var REACT_EXPR = ['脸红', '星星眼', '调皮', '开心兴奋', '冒爱心'];

  var EXPR_LINES = {
    '脸红': '呜哇…脸好烫！', '爱心眼': '最最喜欢你啦！', '星星眼': '哇——闪闪发光！', '情绪花花': '心情像花一样～',
    '心跳': '扑通扑通…', '开心兴奋': '好耶好耶！', '悲伤': '呜呜…有点难过…', '大哭': '哇啊啊——',
    '生气': '哼！我生气了哦！', '晕晕': '转呀转呀…头好晕～', '流汗': '呼…好紧张…', '问号': '嗯？怎么啦？',
    '感叹号': '原来是这样呀！', '阴暗': '让我一个人待会儿…', '调皮': '嘿嘿～逗你的！', '闭眼口水': '嘿嘿…梦到好吃的了…',
    '吐魂': '灵魂出窍中…', '吐舌': '略略略～', '呆呆眼': '发呆中…', '冒爱心': '爱心冒出来啦～',
    '圆眼镜': '圆圆的眼镜，好学生模式！', '方眼镜': '方框眼镜，斯文登场～', '椭圆眼镜': '椭圆眼镜，刚刚好！',
    '墨镜': '墨镜一戴，我就是最酷的鱼！', '头箍': '这个头箍可爱吗？', '单边马尾': '换个发型，换个心情～',
    '蝴蝶结贴纸': '蝴蝶结，贴在这里好不好看？', '猫猫贴纸': '喵～今天是猫猫贴纸！', '兔兔贴纸': '兔兔贴纸，软乎乎的～',
    '头顶鲸': '小鲸鱼在头顶游泳～', '鲸鱼放桌上': '鲸鱼宝宝陪我写作业～', '桌面巴菲': '是桌面巴菲！甜甜的～',
    '蛋包饭': '蛋包饭——来一口？', '桌面粉魔爪': '嘿嘿，伸出小魔爪～', '魔爪换色': '换个颜色的魔爪！',
    '双手比耶': '耶！今天也要顺利哦！', '喵喵手': '喵喵手，招财！', '手机换色': '手机换色啦～',
    '深色桌布': '深色桌布，看起来更安静呢。', '画笔': '拿起小画笔，画画时间！', '橡皮': '画错了就擦掉，没关系的～',
    '撤回': '撤回一步，重新来～', '点菜按下': '按下点菜按钮！', '挤番茄酱': '番茄酱要多多的才好吃！'
  };

  var ACTION_CFG = {
    'BubbleGum': { label: '吹泡泡', duration: 5250, loop: false, bubble: '哇，泡泡会飘到哪里去呢？', autoBubble: '呼——大泡泡！' },
    'Hammer': { label: '敲木槌', duration: 5100, loop: false, bubble: '咚！今天的好运气，敲出来啦～', autoBubble: '咚！敲走烦恼～' },
    'Ketchup': { label: '番茄酱蛋包饭', duration: 5300, loop: false, bubble: '蛋包饭要挤满番茄酱才香！', autoBubble: '哇…好香的蛋包饭！' },
    'SprayWater': { label: '喷水降温', duration: 2900, loop: true, bubble: '噗呲噗呲——小鲸鱼也凉快一下吧！', autoBubble: '噗呲——喷点水花！', extra: { 'jingyu': 1 } },
    'OpenCase': { label: '打开小箱子', duration: 3000, loop: true, bubble: '打开小箱子，里面藏着什么呀？', autoBubble: '箱子里会是什么呢？' },
    'Selfie': { label: '自拍一张', duration: 3600, loop: false, bubble: '咔嚓——和你拍一张！', autoBubble: '咔嚓！拍到好看的了～' },
    'SelfieQuick': { label: '快速自拍', duration: 2700, loop: true, bubble: '茄子～再来一张！', autoBubble: '茄子——茄子！' }
  };
  var AUTO_ACTIONS = ['BubbleGum', 'Hammer', 'Ketchup', 'Selfie', 'SprayWater', 'OpenCase', 'SelfieQuick'];
  var AUTO_EXPRS = ['脸红', '星星眼', '墨镜', '猫猫贴纸', '头顶鲸', '冒爱心', '开心兴奋', '调皮', '问号'];

  /* 这些是道具 / 一次性动画参数；不在 Idle/物理里使用，每帧清零可避免上一条动作的道具赖着不走。
     保留 j*、c*、paopao*、maoshou2..7 给 Idle 与物理；表情覆盖在清理之后施加。 */
  var PROP_ZERO = ['baleite', 'jingyu', 'danbaofan', 'danbaofan2', 'danbaoX', 'danbaoY', 'danbaoz', 'danbaoY2',
    'aixing', 'pengshui', 'mozhua', 'mozhua2', 'point', 'pointX', 'pointY', 'pointZ', 'pointY2', 'pointZ2',
    'chehui', 'bi', 'pi', 'phone', 'phone2', 'phone3', 'phone4', 'phone5', 'phone6', 'phone7', 'phone8',
    'maoshou', 'chuipaopao', 'chuipaopao1', 'chuipaopao2', 'chuipaopao3', 'chuipaopao4', 'chuipaopao5',
    'chuipaopao6', 'chuipaopao7', 'fangzhuoshang', 'love'];

  /* v1.5.0：重新露出 v1.3.0 的白板桌（Part18 桌布组1 挂在 Part35 下，Part109 是桌上的巴菲），
     音乐按钮改成摆在桌面上的五只白瓷小碟。Part114 是白板上的画笔/橡皮/撤回图标组，
     常隐它即可得到干净桌面；注意不能隐藏它的父部件 Part112 或 Part18 的父部件 Part35，
     否则子部件的绘制会被一起压掉。Part122/123 点菜板、Part10/15 鼠标垫、Part37 键盘桌
     是旧桌变体，常隐。Part119/121 蛋包饭、Part162 锤子箱等动作道具不能常隐，
     仍交由 PROP_ZERO 和动作参数在需要时显示。 */
  var DESK_PARTS = ['Part114', 'Part122', 'Part123', 'Part10', 'Part15', 'Part37'];

  /* ------------------------- 气泡 / 表情 ------------------------- */
  function hideBubble() {
    clearTimeout(state.speechTimer);
    bubble.classList.remove('on');
  }
  function showBubble(text, ms) {
    if (!text || state.sleeping) return;
    clearTimeout(state.speechTimer);
    bubbleText.textContent = text;
    bubble.classList.add('on');
    state.speechTimer = setTimeout(function () { bubble.classList.remove('on'); }, ms || 2600);
  }

  function stopActionSilent() {
    if (!state.action) return;
    state.action = null;
    try { state.model.internalModel.motionManager.stopAllMotions(); state.model.motion('Idle', 0, 3, { loop: true }); } catch (e) {}
    info.action = null;
  }
  function finishAction() {
    if (!state.action) return;
    stopActionSilent();
    state.nextAuto = performance.now() + rand(14000, 24000);
  }

  function cancelHold(reschedule) {
    var had = !!state.hold;
    state.hold = null;
    info.hold = null;
    if (had && reschedule !== false && !state.action && !state.eating) {
      state.nextAuto = performance.now() + rand(12000, 20000);
    }
  }

  function startAction(name, isAuto) {
    if (!state.ready || state.sleeping || state.eating || state.dragging) return false;
    var cfg = ACTION_CFG[name];
    if (!cfg) return false;
    if (state.action && state.action.name === name) return true;
    stopActionSilent();
    cancelHold(false);
    var mm = state.model.internalModel.motionManager;
    try { mm.stopAllMotions(); } catch (e) {}
    try {
      state.model.motion(name, 0, 3, { loop: !!cfg.loop });
    } catch (e) {
      info.error = 'motion ' + name + ': ' + e;
      return false;
    }
    state.action = { name: name, until: performance.now() + cfg.duration, cfg: cfg, auto: !!isAuto };
    info.action = { name: name, auto: !!isAuto };
    state.lastAuto = name;
    state.autoStarted = performance.now();
    if (!isAuto) {
      showBubble(cfg.bubble, 2800);
    } else {
      if (Math.random() < 0.65) showBubble(cfg.autoBubble || cfg.bubble, 2400);
    }
    return true;
  }

  function applyExpression(name, opts) {
    opts = opts || {};
    if (!state.ready || state.sleeping || state.eating) return false;
    if (!name || name === '默认' || name === '原样' || name === '恢复原样') {
      cancelHold(true);
      if (!opts.silent) showBubble(pick(['变回原样啦～', '嗯哼，清清爽爽！', '好，这样就自在了。']), 2200);
      return true;
    }
    var p = state.expParams[name];
    if (!p || !p.length) {
      if (!opts.silent) showBubble('这个表情我还没准备好呢…', 2200);
      return false;
    }
    stopActionSilent();
    var auto = !!opts.auto;
    var dur = auto ? (opts.duration || rand(4400, 5800)) : Infinity;
    state.hold = { name: name, params: p, until: performance.now() + dur, manual: !auto };
    info.hold = { name: name, manual: !auto };
    state.lastAuto = name;
    if (!opts.silent) showBubble(EXPR_LINES[name] || '这样好看吗？', 2700);
    if (auto) state.nextAuto = performance.now() + dur + rand(3000, 6000);
    return true;
  }

  /* ------------------------- 干饭动画 ------------------------- */
  function clearEatTimers() {
    for (var i = 0; i < state.eatTimers.length; i++) clearTimeout(state.eatTimers[i]);
    state.eatTimers.length = 0;
  }

  function finishEatBubble() {
    var n = state.eatCount, name = state.eatFirst, fails = state.eatFails;
    var msg;
    if (n > 1) msg = '啊呜啊呜～' + n + ' 个坏东西都被我吃进回收站啦！真香～';
    else msg = '啊呜～「' + shortName(name) + '」已经进回收站啦，真香！';
    if (fails > 0) msg += ' 还有 ' + fails + ' 个太硬了没吃动…';
    showBubble(msg, 4600);
  }

  function shortName(name) {
    name = String(name || '坏东西');
    return name.length > 14 ? (name.slice(0, 7) + '…' + name.slice(-5)) : name;
  }

  function startEat(count, first, fails, msg) {
    if (!state.ready || state.sleeping) return;
    stopActionSilent();
    cancelHold(false);
    hideBubble();
    clearEatTimers();
    clearTimeout(state.eatDoneTimer);
    state.eating = true;
    info.eating = true;
    state.eatCount = count; state.eatFirst = first || ''; state.eatFails = fails || 0;
    document.body.classList.remove('react');
    document.body.classList.add('eating');
    riceScene.classList.remove('show', 'leaving');
    void riceScene.offsetWidth;
    riceScene.classList.add('show');
    state.eatTimers.push(setTimeout(function () {
      riceScene.classList.remove('show');
      riceScene.classList.add('leaving');
      document.body.classList.remove('eating');
    }, 4750));
    state.eatTimers.push(setTimeout(function () {
      riceScene.classList.remove('show', 'leaving');
      state.eating = false;
      info.eating = false;
      if (msg) showBubble(msg, 4600); else finishEatBubble();
      state.nextAuto = performance.now() + rand(14000, 24000);
    }, 5200));
    state.eatTimers.push(setTimeout(function () {
      if (!state.eating) state.eatDoneTimer = 0;
    }, 5300));
  }

  /* 由宿主在删除操作结束后调用：ok=是否至少有东西成功；fails=失败数量；msg=错误说明 */
  function onDeleteResult(ok, count, first, fails, msg) {
    if (state.sleeping) return;
    if (ok && count > 0) {
      startEat(count, first, fails || 0, null);
    } else {
      hideBubble();
      showBubble(msg || '这个东西我吃不动诶…', 3800);
    }
  }
  function onOpenResult(ok, count, msg) {
    if (state.sleeping) return;
    if (ok) {
      var text = count > 1 ? ('打开啦～一共 ' + count + ' 个，慢慢看哦！') : pick(['好耶，打开啦～', '这就帮你打开！', '打开啦，看看是什么～']);
      showBubble(text, 2800);
    } else {
      showBubble(msg || '打不开这个呢…', 3800);
    }
  }

  function shortArchiveName(name) {
    name = String(name || '压缩文件');
    return name.length > 24 ? (name.substring(0, 12) + '…' + name.substring(name.length - 9)) : name;
  }
  function formatBytes(n) {
    n = Number(n) || 0;
    if (n <= 0) return '0 B';
    if (n < 1024) return Math.round(n) + ' B';
    if (n < 1048576) return Math.round(n / 1024) + ' KB';
    return (n / 1048576).toFixed(1) + ' MB';
  }
  function onCompressStart(count) {
    if (state.sleeping) return;
    var text = count > 1 ? ('收到 ' + count + ' 个项目，正在打包压缩…') : '收到啦，正在打包压缩…';
    showBubble(text, 60000);
  }
  /* 由宿主在 ZIP 打包结束后调用 */
  function onCompressResult(ok, count, name, bytes, sourceBytes, msg) {
    if (state.sleeping) return;
    if (ok) {
      var text = '压缩好啦：' + shortArchiveName(name) + '（' + count + ' 个文件，' + formatBytes(bytes) + '）';
      showBubble(text, 4800);
    } else {
      var m = String(msg || '');
      if (m.length > 28) m = m.substring(0, 28) + '…';
      showBubble('压缩失败了…' + (m ? ('（' + m + '）') : ''), 4200);
    }
  }

  /* 点击 / 招呼：说话 + 小幅弹跳 + 偶尔的小表情 */
  function react(kind) {
    if (!state.ready || state.sleeping || state.eating) return;
    if (state.pointerDown) return;
    var phrase;
    if (kind === 'tray') phrase = pick(['我在这儿呢～', '鼠标在叫我吗？我在这里！', '嘿嘿，找到我啦～']);
    else if (kind === 'home') phrase = pick(['回到角落啦，我乖乖待着～', '还是这里最舒服～']);
    else if (kind === 'greet') phrase = pick(['嗨～今天也请多关照！', '大肥鱼来啦！想我了没～', '我回来啦～今天也一起玩吧！']);
    else if (kind === 'file') phrase = pick(['有文件或文件夹要给我吗？拖过来吧～', '拖文件或文件夹给我，我可以帮你打开或者吃掉它！']);
    else {
      var now = performance.now();
      phrase = (now - state.lastClickAt < 2500) ? pick(['哈哈，好痒呀！', '再戳我要鼓起脸啦！', '讨厌啦，人家会害羞的…']) : pick(PHRASES);
      state.lastClickAt = now;
    }
    showBubble(phrase, 2600);
    if (!state.action && !state.hold) {
      if (kind === 'greet' || kind === 'click' || !kind) {
        var names = kind === 'click' || !kind ? REACT_EXPR : ['脸红', '星星眼'];
        var rn = pick(names);
        if (state.expParams[rn]) {
          state.hold = { name: rn, params: state.expParams[rn], until: performance.now() + rand(1500, 2200), manual: false };
          info.hold = { name: rn, manual: false };
        }
      }
    }
    document.body.classList.remove('react');
    void document.body.offsetWidth;
    if (kind !== 'home') {
      document.body.classList.add('react');
      clearTimeout(state.reactTimer);
      state.reactTimer = setTimeout(function () { document.body.classList.remove('react'); }, 560);
    }
  }

  function setAuto(on) {
    state.auto = !!on;
    info.auto = state.auto;
    if (state.sleeping) return;
    if (state.auto) {
      state.nextAuto = performance.now() + rand(state.autoFast ? 1200 : 10000, state.autoFast ? 1800 : 16000);
      showBubble('好耶，我自己找点乐子啦～', 2200);
    } else {
      showBubble('好吧，我就安安静静陪着你。', 2300);
    }
  }
  function setAutoTest(on) {
    state.autoFast = !!on;
    state.auto = true;
    info.auto = true; info.autoFast = state.autoFast;
    state.nextAuto = performance.now() + 1400;
  }
  function setDropHover(on) {
    if (state.sleeping) on = false;
    if (state.eating) on = false;
    document.body.classList.toggle('dropping', !!on);
    if (on) hideBubble();
  }

  /* v1.5.1：用户锁屏 / 离开桌面时，宿主先调用 sleep() 停掉渲染与定时器，
     再把 WebView2 隐藏并挂起；回来后调用 wake() 从暂停点继续计时。 */
  function sleepPet() {
    if (!state.ready || state.sleeping) return false;
    state.sleeping = true;
    info.sleeping = true;
    state.pausedAt = performance.now();
    try {
      stopActionSilent();
      cancelHold(false);
      hideBubble();
      clearTimeout(state.reactTimer);
      clearEatTimers();
      clearTimeout(state.eatDoneTimer);
      state.eatDoneTimer = 0;
      state.eating = false;
      info.eating = false;
      state.pointerDown = false;
      state.dragging = false;
      document.body.classList.remove('eating', 'react', 'dragging', 'dropping');
      if (riceScene) riceScene.classList.remove('show', 'leaving');
      if (state.app && state.app.ticker) state.app.ticker.stop();
    } catch (e) {}
    return true;
  }
  function wakePet() {
    if (!state.sleeping) return false;
    state.sleeping = false;
    info.sleeping = false;
    var now = performance.now();
    if (state.pausedAt) {
      state.startedAt += now - state.pausedAt;
      state.pausedAt = 0;
    }
    state.nextAuto = now + rand(14000, 24000);
    try { if (state.app && state.app.ticker) state.app.ticker.start(); } catch (e) {}
    return true;
  }

  /* ------------------------- 主启动 ------------------------- */
  (async function boot() {
    try {
      // 碗里的米粒
      try {
        var seed = 20261228;
        function rnd() { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; }
        var ns = 'http://www.w3.org/2000/svg';
        var n = 0, guard = 0;
        while (n < 58 && guard++ < 800) {
          var x = 70 + rnd() * 220, y = 80 + rnd() * 86;
          var dx = (x - 180) / 118, dy = (y - 128) / 62;
          if (dx * dx + dy * dy > 0.95) continue;
          var el = document.createElementNS(ns, 'ellipse');
          el.setAttribute('cx', x.toFixed(1)); el.setAttribute('cy', y.toFixed(1));
          el.setAttribute('rx', (3.4 + rnd() * 2.6).toFixed(1)); el.setAttribute('ry', (1.7 + rnd() * 1.2).toFixed(1));
          el.setAttribute('transform', 'rotate(' + (-28 + rnd() * 56).toFixed(0) + ' ' + x.toFixed(1) + ' ' + y.toFixed(1) + ')');
          el.setAttribute('fill', rnd() > 0.35 ? '#ffffff' : '#f6f1dd');
          el.setAttribute('stroke', '#d9e2d7'); el.setAttribute('stroke-width', '1');
          riceGrains.appendChild(el); n++;
        }
      } catch (eg) {}

      if (loadText) loadText.textContent = '正在叫醒大肥鱼…';
      var vendor = window.__dshLive2dPetVendor;
      if (!vendor) throw new Error('Live2D 运行时资源缺失（live2d-vendor.js）');
      if (vendor.configureCubismSDK) vendor.configureCubismSDK({ memorySizeMB: 64 });
      if (vendor.extensions && vendor.extensions.add && vendor.Live2DPlugin) vendor.extensions.add(vendor.Live2DPlugin);
      var app = new vendor.Application();
      var w = Math.max(1, window.innerWidth), h = Math.max(1, window.innerHeight);
      await app.init({
        width: w, height: h, backgroundAlpha: 0, antialias: false,
        autoDensity: false, resolution: 1, preference: 'webgl', preserveDrawingBuffer: false,
        powerPreference: 'low-power'
      });
      // 桌宠不需要 60 FPS 的软件 WebGL：30 FPS 足以让 Live2D 顺滑，同时降低部分 CPU 与显存开销。
      try { app.ticker.maxFPS = 30; } catch (e) {}
      app.canvas.style.width = '100%'; app.canvas.style.height = '100%';
      app.canvas.setAttribute('aria-hidden', 'true');
      stageHost.appendChild(app.canvas);
      state.app = app;
      if (loadText) loadText.textContent = '大肥鱼正在游过来…';

      var model = await vendor.Live2DModel.from('model/c_0120.model3.json', {
        autoUpdate: false, autoHitTest: false, autoFocus: false, eyeBlink: true, lod: 'full'
      });
      state.model = model;
      state.startedAt = performance.now();
      app.stage.addChild(model);

      var source = { width: model.width, height: model.height };
      info.sourceW = source.width; info.sourceH = source.height;
      // v1.5.0：恢复 v1.3.0 的白板桌，把窗口裁到“人物 + 桌子”的紧凑范围，音乐小碟摆在桌面上。
      // 以 388x344 逻辑基准（DComp 四舍五入后实际 388x344）；保持 fit=0.1070 时，
      // 人物+桌子的可见 bbox 在基准下约为 x 2..385、y 2..341，上下左右仅留 2~3px 透明边；
      // 缩放（50%–200%）时由宿主等比改窗口，这里按 u 等比放置模型和桌面小碟。
      function layout() {
        var ww = Math.max(1, window.innerWidth), hh = Math.max(1, window.innerHeight);
        app.renderer.resize(ww, hh);
        info.width = ww; info.height = hh;
        var u = Math.max(0.25, Math.min(ww / 388, hh / 344));
        document.documentElement.style.setProperty('--ui-scale', u.toFixed(4));
        var fit = 0.1070 * u;
        model.anchor.set(0.5, 0.5);
        model.scale.set(fit, fit);
        model.position.set(160 * u, 180.9 * u);
        info.layout = { u: u, fit: fit, x: 160 * u, y: 180.9 * u };
      }
      layout();
      window.addEventListener('resize', layout);

      // 索引表（247 个参数）与角色元数据
      var core = model.internalModel.coreModel;
      state.core = core;
      var ids = core._model.parameters.ids, im = {};
      for (var i = 0; i < core.getParameterCount(); i++) {
        var idn = ids[i];
        var nm = idn && idn.s !== undefined ? idn.s : (idn && idn.getString ? idn.getString().s : String(idn));
        im[nm] = i;
      }
      state.idx = im;

      // 隐藏旧学习桌相关部件（纯字符串不能直接喂给 coreModel.getPartIndex，需用部件 Id 的索引）
      try {
        var pids = core._model && core._model.parts ? core._model.parts.ids : null;
        if (pids) {
          var pim = {};
          for (var pi = 0; pi < core.getPartCount(); pi++) {
            var pidv = pids[pi];
            var pnm = pidv && pidv.s !== undefined ? pidv.s : (pidv && pidv.getString ? pidv.getString().s : String(pidv));
            pim[pnm] = pi;
          }
          for (var di = 0; di < DESK_PARTS.length; di++) {
            if (pim[DESK_PARTS[di]] !== undefined) state.partIdx.push(pim[DESK_PARTS[di]]);
          }
          info.hiddenParts = state.partIdx.length;
        }
      } catch (ep) {}

      var mm = model.internalModel.motionManager;
      var defs = mm.motionGroups || mm.definitions || {};
      Object.keys(defs).forEach(function (k) { if (k !== 'Idle') info.motions.push(k); state.motionNames.push(k); });
      var em = mm.expressionManager;
      var ed = em ? (em.definitions || []) : [];
      ed.forEach(function (d) {
        if (d && d.Name) {
          info.expressions.push(d.Name);
          state.exprNames.push(d.Name);
          if (d.File) state.expFiles[d.Name] = d.File;
        }
      });
      if (!state.exprNames.length) {
        state.exprNames = Object.keys(EXPR_LINES);
        info.expressions = state.exprNames.slice();
      }

      // 预载 44 个表情的参数定义（读取 exp3 后由我们自己在 update 之后覆盖，以实现稳定持妆）
      await Promise.all(state.exprNames.map(function (name) {
        var file = state.expFiles[name];
        if (!file) { state.expParams[name] = []; return Promise.resolve(); }
        // definitions 里是 Name（中文显示名）→ File（英文文件名），必须按 File 取，不能拿中文名拼路径。
        return fetch('model/' + file)
          .then(function (r) { if (!r.ok) throw new Error(r.status); return r.json(); })
          .then(function (j) {
            var arr = [];
            (j.Parameters || []).forEach(function (p) {
              var ix = im[p.Id];
              if (ix !== undefined) arr.push([ix, Number(p.Value) || 0, p.Blend || 'Add']);
            });
            state.expParams[name] = arr;
          })
          .catch(function () { state.expParams[name] = []; });
      }));

      // 初始待机
      try { model.motion('Idle', 0, 3, { loop: true }); } catch (e) {}

      var last = performance.now();
      var lastBlinkCheck = 0;
      app.ticker.add(function () {
        var now = performance.now();
        var dt = Math.min(0.1, (now - last) / 1000);
        last = now;
        if (!state.ready || state.sleeping) return;
        try {
          model.internalModel.update(dt * 1000, now - state.startedAt);

          // 先隐藏旧桌部件，再处理道具 / 表情 / 动作的覆盖，保证任何表情都不会把白板带回来。
          for (var hpz = 0; hpz < state.partIdx.length; hpz++) {
            state.core.setPartOpacityByIndex(state.partIdx[hpz], 0);
          }

          var cc = state.core;
          // 动作期间保留动作道具；其余时间清掉一次性道具，防止残留
          if (!state.action) {
            for (var z = 0; z < PROP_ZERO.length; z++) {
              var zi = im[PROP_ZERO[z]];
              if (zi !== undefined) cc.setParameterValueByIndex(zi, 0);
            }
          } else {
            // 少数动作需要额外保持的道具（例如喷水时头顶的鲸鱼）
            var extra = state.action.cfg.extra;
            if (extra) for (var ek in extra) {
              if (im[ek] !== undefined) cc.setParameterValueByIndex(im[ek], extra[ek]);
            }
            if (now >= state.action.until && !state.eating) {
              finishAction();
            }
          }

          // 表情覆盖（在 internal.update 之后施加，所以不会被 loadParameters 冲掉）
          if (state.hold) {
            if (!state.hold.manual && now >= state.hold.until) {
              cancelHold(true);
              state.nextAuto = now + rand(12000, 18000);
            } else {
              var hp = state.hold.params;
              for (var hi = 0; hi < hp.length; hi++) {
                cc.setParameterValueByIndex(hp[hi][0], hp[hi][1]);
              }
            }
          }

          // 自动卖萌调度
          if (state.auto && !state.action && !state.hold && !state.eating && !state.pointerDown && !state.dragging && now >= state.nextAuto) {
            maybeAuto(now);
          }
        } catch (e) {
          if (!info.tickError) info.tickError = String(e);
        }
      });

      state.ready = true; info.ready = true;
      if (loading) loading.classList.add('hide');
      info.motions = state.motionNames.slice();
      send('ready');
      send('musicQuery');

      // 开场问候
      setTimeout(function () {
        if (!state.eating) showBubble(pick(['嗨～今天也请多关照！', '我回来啦～今天也一起玩吧！', '呼哇——大肥鱼睡醒啦！']), 3200);
      }, 650);
      state.nextAuto = performance.now() + rand(13000, 22000);
    } catch (e) {
      info.error = String((e && e.message) || e);
      showFatal('大肥鱼没能游起来：' + info.error);
    }
  })();

  function maybeAuto(now) {
    state.nextAuto = now + 4000; // 防止异步间隔里连续触发
    var pool, name, r = Math.random();
    if (r < 0.74) {
      pool = AUTO_ACTIONS.filter(function (n) { return n !== state.lastAuto && state.motionNames.indexOf(n) >= 0; });
      if (!pool.length) return;
      name = pick(pool);
      if (startAction(name, true)) {
        state.nextAuto = performance.now() + state.action.cfg.duration + 4000;
      }
    } else {
      pool = AUTO_EXPRS.filter(function (n) { return n !== state.lastAuto && state.expParams[n] && state.expParams[n].length; });
      if (!pool.length) return;
      name = pick(pool);
      var dur = rand(4200, 5800);
      if (applyExpression(name, { auto: true, duration: dur, silent: Math.random() < 0.25 })) {
        state.nextAuto = performance.now() + dur + rand(3000, 6000);
      }
    }
  }

  /* ------------------------- 鼠标 / 触摸 / 滚轮 ------------------------- */
  var ptr = { id: null, x: 0, y: 0, dragging: false, down: false };

  function onPointerDown(e) {
    if (e.target && e.target.closest && e.target.closest('#musicDeck')) return;
    if (!state.ready || e.button !== 0) return;
    if (state.eating) { e.preventDefault(); return; }
    ptr.id = e.pointerId; ptr.x = e.clientX; ptr.y = e.clientY; ptr.down = true; ptr.dragging = false;
    state.pointerDown = true;
    send('pointerdown', { x: Math.round(e.clientX), y: Math.round(e.clientY) });
    hideBubble();
    document.body.classList.add('dragging'); // cursor: grabbing；正式拖动从阈值后才通知宿主
    try { stageHost.setPointerCapture(e.pointerId); } catch (err) {}
    e.preventDefault();
  }
  function onPointerMove(e) {
    if (!ptr.down || e.pointerId !== ptr.id) return;
    var dx = e.clientX - ptr.x, dy = e.clientY - ptr.y;
    if (!ptr.dragging && Math.sqrt(dx * dx + dy * dy) > 5) {
      ptr.dragging = true; state.dragging = true;
      send('dragStart');
    }
    if (ptr.dragging) {
      send('dragMove');
      e.preventDefault();
    }
  }
  function endPointer(e, cancelled) {
    if (!ptr.down || (e.pointerId !== undefined && e.pointerId !== ptr.id)) return;
    var wasDrag = ptr.dragging;
    ptr.down = false; ptr.dragging = false; ptr.id = null;
    state.pointerDown = false; state.dragging = false;
    document.body.classList.remove('dragging');
    try { stageHost.releasePointerCapture(e.pointerId); } catch (err) {}
    if (wasDrag) {
      send('dragEnd');
    } else if (!cancelled) {
      var kind = (e.button === 2) ? 'tray' : 'click';
      react(kind);
    }
  }
  window.addEventListener('pointerdown', onPointerDown, true);
  window.addEventListener('pointermove', onPointerMove, true);
  window.addEventListener('pointerup', function (e) { endPointer(e, false); }, true);
  window.addEventListener('pointercancel', function (e) { endPointer(e, true); }, true);
  window.addEventListener('contextmenu', function (e) {
    e.preventDefault();
    if (e.target && e.target.closest && e.target.closest('#musicDeck')) return;
    if (state.eating || !state.ready) return;
    hideBubble();
    send('menu');
  });
  window.addEventListener('wheel', function (e) {
    if (!e.ctrlKey) return;
    e.preventDefault();
    var now = performance.now();
    if (now - (window.__lastWheel || 0) < 70) return;
    window.__lastWheel = now;
    send(e.deltaY < 0 ? 'zoomIn' : 'zoomOut');
  }, { passive: false });
  window.addEventListener('dragstart', function (e) { e.preventDefault(); });
  window.addEventListener('dragover', function (e) { e.preventDefault(); });
  window.addEventListener('drop', function (e) { e.preventDefault(); });
  document.addEventListener('keydown', function (e) {
    if (e.key === 'Escape' && state.hold) cancelHold(true);
  });

  /* 供宿主菜单与调试使用 */
  window.pet = {
    action: function (name) { return startAction(name, false); },
    expression: function (name) { return applyExpression(name, { auto: false }); },
    resetExpression: function () { cancelHold(true); showBubble('变回原样啦～', 2200); return true; },
    setAuto: setAuto,
    setAutoTest: setAutoTest,
    setDropHover: setDropHover,
    onOpenResult: onOpenResult,
    onDeleteResult: onDeleteResult,
    onCompressStart: onCompressStart,
    onCompressResult: onCompressResult,
    react: react,
    greet: function () { react('greet'); },
    home: function () { react('home'); },
    notice: function (text) { showBubble(String(text || ''), 3400); return true; },
    idle: function () {
      if (state.sleeping) return false;
      stopActionSilent();
      cancelHold(false);
      if (!state.eating) showBubble('那我先歇一会儿啦～', 2200);
      state.nextAuto = performance.now() + rand(12000, 22000);
      return true;
    },
    bubblesOff: hideBubble,
    music: {
      click: function (cmd) { musicCommand(cmd); },
      state: function () { return { source: music.source, playing: music.playing, running: music.running, busy: music.busy }; }
    },
    sleep: sleepPet,
    wake: wakePet,
    debugState: function () {
      return {
        ready: state.ready, error: info.error, action: state.action ? state.action.name : null,
        hold: state.hold ? state.hold.name : null, holdManual: state.hold ? state.hold.manual : false,
        eating: state.eating, sleeping: state.sleeping, auto: state.auto, autoFast: state.autoFast, nextAuto: Math.round(state.nextAuto),
        lastAuto: state.lastAuto, motions: state.motionNames, expressions: state.exprNames.length,
        actionUntil: state.action ? Math.round(state.action.until) : 0, now: Math.round(performance.now()),
        audioHint: '', startedAt: Math.round(state.startedAt)
      };
    },
    debug: {
      state: state, info: info,
      forceAction: function (n) { return startAction(n, false); },
      forceExpression: function (n) { return applyExpression(n, { auto: false, silent: true }); },
      reset: function () { stopActionSilent(); cancelHold(false); state.eating = false; clearEatTimers(); document.body.classList.remove('eating'); riceScene.classList.remove('show', 'leaving'); hideBubble(); },
      setNextAuto: function (ms) { state.nextAuto = performance.now() + ms; }
    }
  };

  /* 宿主（WebView2）发来的菜单 / 文件结果消息 */
  if (window.chrome && window.chrome.webview && window.chrome.webview.addEventListener) {
    window.chrome.webview.addEventListener('message', function (e) {
      var d = e.data;
      if (typeof d === 'string') { try { d = JSON.parse(d); } catch (err) { return; } }
      if (!d || !d.cmd || !window.pet) return;
      try {
        switch (d.cmd) {
          case 'action': window.pet.action(d.name); break;
          case 'expression': window.pet.expression(d.name); break;
          case 'resetExpression': window.pet.resetExpression(); break;
          case 'setAuto': window.pet.setAuto(!!d.on); break;
          case 'greet': window.pet.greet(); break;
          case 'home': window.pet.home(); break;
          case 'react': window.pet.react(d.kind || 'file'); break;
          case 'notice': window.pet.notice(d.text || ''); break;
          case 'idle': window.pet.idle(); break;
          case 'sleep': window.pet.sleep(); break;
          case 'wake': window.pet.wake(); break;
          case 'dropHover': window.pet.setDropHover(!!d.on); break;
          case 'openResult': window.pet.onOpenResult(!!d.ok, d.count || 0, d.msg || ''); break;
          case 'deleteResult': window.pet.onDeleteResult(!!d.ok, d.count || 0, d.first || '', d.fails || 0, d.msg || ''); break;
          case 'compressStart': window.pet.onCompressStart(d.count || 0); break;
          case 'compressResult': window.pet.onCompressResult(!!d.ok, d.count || 0, d.name || '', d.bytes || 0, d.sourceBytes || 0, d.msg || ''); break;
          case 'musicState':
            music.source = d.source === 'qq' ? 'qq' : 'netease';
            music.playing = !!d.playing;
            music.running = !!d.running;
            music.busy = false;
            updateMusicUI();
            break;
          case 'musicBusy':
            music.busy = !!d.on;
            updateMusicUI();
            break;
        }
      } catch (err) {}
    });
  }

  setupMusicUI();
})();
