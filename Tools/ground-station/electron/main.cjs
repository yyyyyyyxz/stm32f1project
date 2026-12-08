const { app, BrowserWindow, dialog, session } = require('electron')
const path = require('path')

const isDev = process.argv.includes('--dev')

function allowSerial(ses) {
  ses.setPermissionCheckHandler((_webContents, permission) => permission === 'serial')
  ses.setDevicePermissionHandler((details) => details.deviceType === 'serial')
  ses.on('select-serial-port', (event, portList, _webContents, callback) => {
    event.preventDefault()
    choosePort(portList).then(callback).catch(() => callback(''))
  })
}

async function choosePort(portList) {
  if (!portList.length) {
    await dialog.showMessageBox({
      type: 'warning',
      title: '没有找到串口',
      message: '请先插上主控板的 USB 串口，然后再连接。',
      buttons: ['知道了'],
    })
    return ''
  }
  const labels = portList.map((port) => port.displayName ? `${port.portName}  ${port.displayName}` : port.portName)
  const { response } = await dialog.showMessageBox({
    type: 'question',
    title: '选择串口',
    message: '选择要连接的串口',
    buttons: labels.concat('取消'),
    cancelId: labels.length,
    noLink: true,
  })
  if (response < 0 || response >= portList.length) return ''
  return portList[response].portId
}

function createWindow() {
  const win = new BrowserWindow({
    width: 1280,
    height: 820,
    minWidth: 960,
    minHeight: 640,
    title: '智能网球小车',
    autoHideMenuBar: true,
    backgroundColor: '#eef3ea',
    icon: path.join(__dirname, '../build/icon.png'),
    webPreferences: {
      contextIsolation: true,
      nodeIntegration: false,
      sandbox: true,
    },
  })

  if (isDev) win.loadURL('http://localhost:5173')
  else win.loadFile(path.join(__dirname, '../dist/index.html'))
}

app.whenReady().then(() => {
  allowSerial(session.defaultSession)
  createWindow()
  app.on('activate', () => {
    if (BrowserWindow.getAllWindows().length === 0) createWindow()
  })
})

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') app.quit()
})
