// Runs the Railty3Server's own gameserver.js for a local check (tools/mpcheck.py
// --railty3): the file itself, unchanged. Only its sockets are kept on this PC:
// every one is bound to 127.0.0.1, and nothing is sent anywhere else.
//
//     node railty3_local.js <gameserver.js> <log>
//
// (or any Electron program, such as VS Code, with ELECTRON_RUN_AS_NODE=1.)
// The log gets a line of JSON whenever the list of games changes.
const dgram = require('dgram');
const fs = require('fs');

const [file, log] = process.argv.slice(2);
const LOCAL = '127.0.0.1';
const write = (o) => fs.appendFileSync(log, JSON.stringify(Object.assign({ time: Date.now() }, o)) + '\n');

const bind = dgram.Socket.prototype.bind;
dgram.Socket.prototype.bind = function (port) { return bind.call(this, port, LOCAL); };
const send = dgram.Socket.prototype.send;
dgram.Socket.prototype.send = function (message, port, address, ...rest) {
  if (address !== LOCAL) {
    write({ blocked: 'a message to another PC' });
    return;
  }
  return send.call(this, message, port, address, ...rest);
};

fs.writeFileSync(log, '');
const gameserver = require(require('path').resolve(file));
write({ started: true });

let last = '';
setInterval(() => {
  const games = gameserver.servers.map((s) => ({
    id: s.id, hostname: s.hostname, mapname: s.mapname, gamemode: s.gamemode, numplayers: s.numplayers,
    maxplayers: s.maxplayers, hostport: s.hostport, externalip: s.externalip, localip: s.localip, statechanged: s.statechanged,
    reachable: s.reachable,
  }));
  const now = JSON.stringify(games);
  if (now !== last) {
    last = now;
    write({ games });
  }
}, 250);
