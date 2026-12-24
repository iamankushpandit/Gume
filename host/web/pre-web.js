// A browser page: the page sets Module.brainoEnv (BRAINO_PANEL and the like)
// before loading this script, and feeds the serial input itself through
// braino_web_input. See tools/game_maker/web/play.html.
Module.preRun = Module.preRun || [];
Module.preRun.push(function () {
  Object.assign(ENV, Module.brainoEnv || {});
  ENV.BRAINO_STDIN = '0';
});
