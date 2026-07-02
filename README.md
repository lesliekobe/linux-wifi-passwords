# WiFi Saved Password Viewer for Linux

A C program that retrieves and displays WiFi network passwords saved on your Linux system.

## ⚠️ Important Notice

**This tool only shows passwords for WiFi networks you have previously connected to on this system.** It reads the locally stored credentials, not passwords from other networks.

## Features

- **NetworkManager support**: Reads passwords from `/etc/NetworkManager/system-connections/`
- **wpa_supplicant support**: Parses `/etc/wpa_supplicant.conf`
- **Current connection info**: Shows SSID and signal strength of connected WiFi
- **Pretty table output**: Colorful ASCII art display
- **SSID filtering**: Show password for a specific network

## Requirements

- Linux OS
- GCC compiler
- Root/sudo privileges (required to read stored passwords)
- NetworkManager or wpa_supplicant for WiFi management

## Build

```bash
gcc wifi_pass.c -o wifi_pass
```

## Usage

```bash
# Show all saved WiFi networks and their passwords
sudo ./wifi_pass

# List network names only (no passwords)
sudo ./wifi_pass --list

# Show password for a specific network
sudo ./wifi_pass "MyWiFiNetwork"

# Show current WiFi connection info
sudo ./wifi_pass --current

# Show help
./wifi_pass --help
```

## Sample Output

```
╔══════════════════════════════════════════════════════════════╗
║           📡 WiFi Password Viewer for Linux                 ║
╚══════════════════════════════════════════════════════════════╝

🔍 Reading saved WiFi networks...

╔══════════════════════════════════════════════════════════════╗
║        📡 WiFi Networks (from NetworkManager)                ║
╚══════════════════════════════════════════════════════════════╝

  📶 SSID: HomeWiFi
  🔑 Password: MySecretPassword123

  📶 SSID: OfficeNetwork
  🔑 Password: OfficePassword456

═══════════════════════════════════════════════════════════════
💡 Tips:
   • Passwords are stored encrypted on your system
   • Use 'nm-connection-editor' to manage WiFi profiles
   • Use 'nmcli con show' to see all connections
═══════════════════════════════════════════════════════════════
```

## How It Works

On Linux, WiFi credentials are stored in system configuration files:

### NetworkManager (Most Common)
```
/etc/NetworkManager/system-connections/<connection-name>
```
Files contain sections like:
```ini
[wifi]
ssid=MyNetwork
hidden=false

[wifi-security]
key-mgmt=WPA-PSK
psk=MyPassword123
```

### wpa_supplicant
```
/etc/wpa_supplicant.conf
```
Contains network blocks:
```ini
network={
    ssid="MyNetwork"
    psk="MyPassword123"
}
```

## Security Notes

- Stored passwords are readable only by root (intentionally)
- This tool cannot retrieve WiFi passwords from networks you haven't connected to
- The passwords are stored in plain text once decrypted by root
- Always be careful when running commands with sudo

## Related Commands

```bash
# List all NetworkManager connections
nmcli con show

# Show WiFi networks
nmcli dev wifi list

# Show specific connection details
nmcli con show "MyNetwork" | grep -i psk

# Using NetworkManager's built-in view
nmcli -s dev wifi list SSID "MyNetwork"
```

## License

MIT License
