import { NoteEntry, PasswordEntry } from "./app/App";

const SERVICE_UUID = '6fe56dde-8e9b-45c5-96ee-7c8aea360a94';
const CHARACTERISTIC_UUID = '46017b0a-60bd-4d8d-9fd9-22d15de3ae0f';

interface BluetoothDevice {
    addEventListener: Function;

}
export class PassManagerBLE {
    constructor() {
        this.bluetoothDevice = null;
    }

    bluetoothDevice: BluetoothDevice | null;

    service = null;
    gattServer = {};

    isLegacyClient() {
        return location.href.includes('/passman');
    }

    async init (dcCb: Function, listCb: Function, metaCb: Function){
        if (this.isLegacyClient()) {
            return this.initBLE(dcCb, listCb, metaCb);
        }

        return this.initRaw(dcCb, listCb, metaCb);
        
    }
    async initRaw (dcCb: Function, listCb: Function, metaCb: Function){
        if (!!window.EventSource) {
            let noteCbTO, noteBatch = "";
            var source = new EventSource('/events');
            let temp = [];
            
            source.addEventListener('open', function(e) {
                console.log("Events Connected");
            }, false);

            source.addEventListener('error', function(e) {
                if (e.target.readyState != EventSource.OPEN) {
                console.log("Events Disconnected");
                }
            }, false);
            
            source.addEventListener('message', function(e) {
                console.log("message", e.data);
            }, false);
            
            source.addEventListener('ready', (e)=> {
                this.readyCb && this.readyCb()
            }, false);
            source.addEventListener('meta', (e)=> {
                const value = e.data;
                metaCb(value.trim());
            }, false);
            source.addEventListener('note', (e) => {
                const value = e.data;
                clearTimeout(noteCbTO);
                noteBatch = value.charAt(0) === "N" ? value.substr(5) : noteBatch + value.substr(5);
                noteCbTO = setTimeout(() => {
                    
                    this.noteCb(noteBatch);
                    noteBatch = "";

                }, 300)
            }, false);
            
            source.addEventListener('list', (e)=> {
                console.log("list emitted", e.data);

                const value = e.data;
                const parsed = value.trim().split('\n');
                const isFinal =  parsed.slice(1).filter(it => it === 'endoflist').length !== 0;
                const newItems = parsed.slice(1).filter(it => it !== 'endoflist')
                .filter(it => !!it.trim()).map(this.parseListItem);
                temp = [...temp, ...newItems];
                if (isFinal) {
                    listCb(temp);
                    temp=[];
                }
            }, false);
        }

        this.listCb = listCb;
        this.metaCb = metaCb;
        return true;

    }
    async initBLE (dcCb: Function, listCb: Function, metaCb: Function){
        try {
            var deviceOptions = {
                optionalServices: [SERVICE_UUID, CHARACTERISTIC_UUID, 0xfe95, 0x1f10],
                acceptAllDevices: true,
            };
            const hideUnknown = false;//document.getElementById('hideUnknown').checked;
            const namePrefix = false;//document.getElementById('namePrefix').value;
            if (hideUnknown) {
                deviceOptions.acceptAllDevices = false;
                deviceOptions.filters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz"
                    .split("")
                    .map((x) => ({ namePrefix: x }));
            }
            if (namePrefix) {
                deviceOptions.acceptAllDevices = false;
                deviceOptions.filters = namePrefix.split(",")
                    .map((x) => ({ namePrefix: x }));
            }


            console.log(deviceOptions)

            if (this.bluetoothDevice !== null) this.bluetoothDevice.gatt.disconnect();
            // resetVariables();
            // addLog("Searching for devices");
            // connectTrys = 0;
            const device = await navigator.bluetooth.requestDevice(deviceOptions)
            this.bluetoothDevice = device;
                // catchAdvertisement(device);
            this.bluetoothDevice.addEventListener('gattserverdisconnected', dcCb);
                // addLog("Connecting to: " + bluetoothDevice.name);
            await this.connect(listCb, metaCb);
            return device;
        } catch(e) {
            this.handleError(e)
        }
    }


    handleCharacteristicChange(event){
        const newValueReceived = new TextDecoder().decode(event.target.value);
        console.warn("Characteristic value changed: ", newValueReceived);
        // retrievedValue.innerHTML = newValueReceived;
        // timestampContainer.innerHTML = getDateTime();
    }
    parseListItem(rawItem: string): PasswordEntry|NoteEntry {
        const splitted = rawItem.split('||');
        const lengthRange = (splitted[4] || '').split('-');
        console.warn(splitted)
        if (splitted[0].includes('.note'))
            return {
                id: splitted[0],
                title: splitted[1],
                contents: decodeURIComponent(splitted[2])
            };
        if (splitted[0].includes('.card'))
            return {
                id: splitted[0],
                title: splitted[1],
                name: splitted[2],
                number: splitted[3],
                exp: splitted[4],
                cvc: splitted[5],
                pin: splitted[6]
            };
        return {
            id: splitted[0],
            service: splitted[1],
            username: splitted[2],
            totpCode: splitted[5],
            ruleWhitelist: splitted[3],
            ruleLimitsMin: parseInt(lengthRange[0]),
            ruleLimitsMax: parseInt(lengthRange[1])
        };
    }

    async connect(listCb, metaCb, noteCb) {
        if (this.isLegacyClient()) {
            return this.connectBLE(listCb, metaCb);
        }else {
            return this.connectRaw(listCb, metaCb);

        }

    }
    async connectRaw(listCb, metaCb) {
    }
    async connectBLE(listCb, metaCb) {

        try {
            const server = await this.bluetoothDevice.gatt.connect()

            // addClog("Found GATT server");
            this.gattServer = server;
            this.service = await this.gattServer.getPrimaryService(SERVICE_UUID);
            // addClog("Found service");
            this.characteristic = await this.service.getCharacteristic(CHARACTERISTIC_UUID);
            await this.characteristic.startNotifications();
            const feedback = new Promise((resolve): void => {
                let temp = [];

                this.characteristic.addEventListener('characteristicvaluechanged', (event) => {
                    this.handleCharacteristicChange(event);
                    const decoder = new TextDecoder('utf-8');
                    const stringValue = decoder.decode(event.target.value);
                    const value = stringValue;
                    // if(value.startsWith('remove_')) {
                    //     return;
                    // }
                    // Process the received data (e.g., as a DataView or ArrayBuffer)
                    console.log('Characteristic value changed:', value);
                    const parsed = value.trim().split('\n');
                    if (parsed[0].trim() === 'note') {
                        this.noteCb(value.substr(6));
                    }else if (parsed[0].trim() === 'list') {
                        const isFinal =  parsed.slice(1).filter(it => it === 'endoflist').length !== 0;
                        const newItems = parsed.slice(1).filter(it => it !== 'endoflist')
                        .filter(it => !!it.trim()).map(this.parseListItem);
                        temp = [...temp, ...newItems];
                        if (isFinal) {
                            listCb(temp);
                            temp=[];
                        }
                    } else if(parsed[0].trim() === 'ready') {
                        console.warn(parsed[0]);
                        this.readyCb && this.readyCb()
                    } else if(parsed[0].trim() === 'meta') {
                        console.warn(parsed);
                        metaCb(value.trim());
                    } else {

                        // window.currentPwdServiceName.value = parsed[0];
                        // window.currentPwdLogin.value = parsed[1];
                        // const ruleLimits = parsed[2];
                        // const rule = ruleLimits.split('||')[0];
                        // window.currentPwdPasswordRuleMinLength.value = "";
                        // window.currentPwdPasswordRuleMaxLength.value = "";
                        // if(ruleLimits.split('||')[1]) {
                        //     window.currentPwdPasswordRuleMinLength.value = ruleLimits.split('||')[1].split('-')[0];
                        //     window.currentPwdPasswordRuleMaxLength.value =  ruleLimits.split('||')[1].split('-')[1];

                        // }
                        // window.currentPwdPasswordRule.value = rule;
                        // if (stringValue.trim()) {

                        //     document.body.classList.remove('show-create');
                        //     document.body.classList.add('show-update');

                        // } else {

                        //     document.body.classList.add('show-create');
                        //     document.body.classList.remove('show-update');

                        // }
                        // console.log(`Value as String: ${stringValue}`);
                    }
                    resolve();  
                    // Example: Read as an integer
                    // const intValue = value.getInt16(0, true); // little-endian
                    // console.log('Integer value:', intValue);
                });
            })
            const data = new TextEncoder().encode('request');
            this.characteristic.writeValueWithoutResponse(data);
            await feedback;

        }catch(e) {
            this.handleError(e)

        }
    }


    buildSubmitUpdatePayload(pwdData: PasswordEntry, chunkCb: Function) {

            let data;
            if(pwdData.type == 'note') {
                this.rest = pwdData.contents;
                const chunk = this.rest.substr(0,100);
                this.rest = this.rest.substr(100);
                data = 'update\n' +pwdData.type + '\n' + pwdData.id + '\n' + pwdData.title + '\n' + chunk;
                this.readyCb = () => {
                    if (this.rest) {
                        const chunk = this.rest.substr(0,100);
                        this.rest = this.rest.substr(100);
                        const data =  new TextEncoder().encode('partupdate\n' +pwdData.type + '\n' + pwdData.id + '\n' + chunk);
                        chunkCb && chunkCb(data);

                    } else {
                        this.readyCb = null;
                    }
                }
            }else if(pwdData.type == 'card') {
                data =  'update\n' +pwdData.type + '\n' + pwdData.id + '\n' + pwdData.title + '\n' + pwdData.name + '\n' + pwdData.number + '\n' + pwdData.exp + '\n' + pwdData.cvc + '\n' + pwdData.pin;
            }else {

                let rule = pwdData.ruleWhitelist || 'rnd1';
                if (pwdData.ruleLimitsMin || pwdData.ruleLimitsMax) {
                    if(!pwdData.ruleLimitsMin || !pwdData.ruleLimitsMax) {
                        alert('wrong pwd rule range');
                        return;
                    }
                    rule += '||'+ pwdData.ruleLimitsMin +'-'+ pwdData.ruleLimitsMax;
                }
                if (pwdData.totpCode) {

                    rule += '||'+ (pwdData.totpCode ? pwdData.totpCode : "");
                }
                data = 'update\n' +pwdData.type + '\n' + pwdData.id + '\n' + pwdData.service + '\n' + pwdData.username + '\n' + rule + (pwdData.password ? '\n' + pwdData.password : '');
            }
            console.warn(data);
            return data;
    }
    async submitUpdate(pwdData: PasswordEntry) {
        
        if (this.isLegacyClient()) {
            return this.submitUpdateBLE(pwdData);
        }
        return this.submitUpdateRaw(pwdData);
    }
    async submitUpdateRaw(pwdData: PasswordEntry) {

        const postResponse = await fetch('/update', {
            method: "POST",
            body: this.buildSubmitUpdatePayload(pwdData, async (chunk) => {
                await fetch('/partupdate', {
                    method: "POST",
                    body: chunk,
                    // …
                });
            }),
            // …
        });
        console.warn(postResponse);
    }
    async submitUpdateBLE(pwdData: PasswordEntry) {
        setTimeout(async () => {

            
            const characteristic = await this.service.getCharacteristic(CHARACTERISTIC_UUID);
            
            console.log("Found the LED characteristic: ", characteristic.uuid);

            let data = this.buildSubmitUpdatePayload(pwdData, (data) => {
                characteristic.writeValueWithoutResponse(data)
            });
                characteristic.writeValueWithoutResponse(new TextEncoder().encode(data));
        }, 300);
    }


    async requestMeta() {
        if (this.isLegacyClient()) {
            return this.requestMetaBLE();
        }
        return this.requestMetaRaw();
    }
    async requestMetaBLE() {
        const data = new TextEncoder().encode('requestmeta');
        this.characteristic.writeValueWithoutResponse(data);

    }
    async requestMetaRaw() {
        const listResponse = await fetch('/meta');
        console.warn(listResponse);
    }

    async requestList(type) {

        if (this.isLegacyClient()) {
            return this.requestListBLE(type);
        }
        return this.requestListRaw(type);
    }
    async requestListRaw(type) {
        const listResponse = await fetch('/list?type=' + type);
        console.warn(listResponse);


    }
    async requestListBLE(type) {
        const data = new TextEncoder().encode('requestlist_'+type);
        console.warn(type)
        this.characteristic.writeValueWithoutResponse(data);
    }

    async requestNote(id) {
        if (this.isLegacyClient()) {
            return this.requestNoteBLE(id);
        }
        return this.requestNoteRaw(id);
    }
    async requestNoteBLE(id) {
        const data = new TextEncoder().encode('requestnote_'+id);
        this.characteristic.writeValueWithoutResponse(data);
    }
    async requestNoteRaw(id) {
        const listResponse = await fetch('/note?id='+id.substr(1));
    }

    async submitTime() {
        setTimeout(() => {

            if (this.isLegacyClient()) {
                return this.submitTimeBLE();
            }
            return this.submitTimeRaw();
        }, 300)
    }
    async submitTimeBLE() {
            const data = new TextEncoder().encode('synctime_'+Date.now());
            this.characteristic.writeValueWithoutResponse(data);
    }
    async submitTimeRaw() {

        const postResponse = await fetch('/synctime', {
            method: "POST",
            body: ''+Date.now(),
            // …
        });
        console.warn(postResponse);
    }

    async submitMeta(dataStr) {
        setTimeout(() => {

            if (this.isLegacyClient()) {
                return this.submitMetaBLE(dataStr);
            }
            return this.submitMetaRaw(dataStr);
        }, 300)
    }
    async submitMetaBLE(dataStr) {
            const data = new TextEncoder().encode('updatemeta\n'+dataStr);
            this.characteristic.writeValueWithoutResponse(data);
    }
    async submitMetaRaw(dataStr) {
        
        const postResponse = await fetch('/meta', {
            method: "POST",
            body: 'updatemeta\n'+dataStr,
            // …
        });
        console.warn(postResponse);
    }

    async submitSorting(dataStr) {
        if (this.isLegacyClient()) {
            return this.submitSortingBLE(dataStr);
        }
        return this.submitSortingRaw(dataStr);
    }
    async submitSortingBLE(dataStr) {
        console.warn(dataStr);
        setTimeout(() => {

            const data = new TextEncoder().encode('updatesorting\n'+dataStr);
            this.characteristic.writeValueWithoutResponse(data);

        }, 1000)
    }
    async submitSortingRaw(dataStr) {
        console.warn(dataStr);
        const postResponse = await fetch('/sort', {
            method: "POST",
            body: 'updatesorting\n'+dataStr.replace('=', ':'),
            // …
        });
        console.warn(postResponse);
    }

    async submit(pwdData: PasswordEntry) {
        if (this.isLegacyClient()) {
            return this.submitBLE(pwdData);
        }
        return this.submitRaw(pwdData);
    }
    buildSubmitPayload(pwdData: PasswordEntry) {
        let rule = pwdData.ruleWhitelist || 'rnd1';
        if (pwdData.ruleLimitsMin || pwdData.ruleLimitsMax) {
            if(!pwdData.ruleLimitsMin || !pwdData.ruleLimitsMax) {
                alert('wrong pwd rule range');
                return;
            }
            rule += '||'+ pwdData.ruleLimitsMin +'-'+ pwdData.ruleLimitsMax;
        }
        if(pwdData.totpCode) {
            rule += '||'+ pwdData.totpCode;
        }
        let data;
        if(pwdData.type == 'note') {
            data = 'create\n' +pwdData.type + '\n' + 'new\n' + pwdData.title + '\n' + pwdData.contents;
        }else if(pwdData.type == 'card') {
            data = 'create\n' +pwdData.type + '\n' + 'new\n' + pwdData.title + '\n' + pwdData.name + '\n' + pwdData.number + '\n' + pwdData.exp + '\n' + pwdData.cvc + '\n' + pwdData.pin;
        }else {

            data = 'create\n' +pwdData.type + '\n' + 'new\n' + pwdData.service + '\n' + pwdData.username + '\n' + rule + '\n' + pwdData.password;
        }
        return data;
    }
    async submitRaw(pwdData: PasswordEntry) {
        const postResponse = await fetch('/create', {
            method: "POST",
            body: this.buildSubmitPayload(pwdData),
            // …
        });
        console.warn(postResponse);
    }
    async submitBLE(pwdData: PasswordEntry) {
        const characteristic = await this.service.getCharacteristic(CHARACTERISTIC_UUID);
        
        console.log("Found the LED characteristic: ", characteristic.uuid, pwdData  );
        const data = this.buildSubmitPayload(pwdData);
        characteristic.writeValueWithoutResponse(new TextEncoder().encode(data));

    }

    async deleteItem(id: string) {
        if (this.isLegacyClient()) {
            return this.deleteItemBLE(id);
        }
        return this.deleteItemRaw(id);
    }
    async deleteItemBLE(id: string) {
        const data = new TextEncoder().encode('remove\n' + id);
        console.warn('remove\n' + id)
        this.characteristic.writeValueWithoutResponse(data);
        
    }
    async deleteItemRaw(id: string) {
        const postResponse = await fetch('/item?id='+id.substring(1), {
            method: "DELETE",
            // …
        });
        console.warn(postResponse);
        
    }

    handleError(e) {
        console.error(e);

    }
}