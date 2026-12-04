-- Server-side admission policy. Client still uses the single BTWCore.ini.
return {
 preauthTimeoutSeconds=60,maxPendingConnections=1024,
 firewallEnabled=true,firewallFile='custom/oblivion_firewall99.json',
 hardwareIPSeconds=86400,maxFirewallLeases=8192,
}
