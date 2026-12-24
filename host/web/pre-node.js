// Node: the process's environment is the firmware's, and standard input is
// read here, a line at a time, and fed to the firmware's serial input
// (braino_web_input), because the firmware's thread cannot block on stdin.
Module.preRun = Module.preRun || [];
Module.preRun.push(function () {
  Object.assign(ENV, process.env);
  ENV.BRAINO_STDIN = '0';
});
(function () {
  var pending = [];
  var ready = false;
  function feed(line) {
    Module.ccall('braino_web_input', null, ['string'], [line + '\n']);
  }
  Module.onRuntimeInitialized = function () {
    ready = true;
    pending.forEach(feed);
    pending = [];
  };
  require('readline').createInterface({ input: process.stdin }).on('line', function (line) {
    if (ready) feed(line); else pending.push(line);
  });
})();
