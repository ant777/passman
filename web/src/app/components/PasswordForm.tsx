import { useState, useMemo, useEffect, useRef } from "react";
import { RefreshCw, Plus, Save, X, QrCode } from "lucide-react";
import { PasswordEntry } from "../App";
import * as ToggleGroup from "@radix-ui/react-toggle-group";
import * as RadioGroup from "@radix-ui/react-radio-group";
import {Textarea} from "../components/ui/textarea";
import * as base32 from 'hi-base32';
import * as protobuf from 'protobufjs';
import { Buffer } from 'buffer';

console.warn(base32)
interface PasswordFormProps {
  onSave: (entry: Omit<PasswordEntry, "id">) => void;
  editEntry?: PasswordEntry | null;
  onCancelEdit?: () => void;
}

function generatePassword(options: {
  length: number;
  uppercase: boolean;
  lowercase: boolean;
  numbers: boolean;
  symbols: boolean;
}): string {
  let chars = "";
  if (options.uppercase) chars += "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  if (options.lowercase) chars += "abcdefghijklmnopqrstuvwxyz";
  if (options.numbers) chars += "0123456789";
  if (options.symbols) chars += "!@#$%^&*()_+-=[]{}|;:,.<>?";
  if (!chars) chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

  let result = "";
  for (let i = 0; i < options.length; i++) {
    result += chars.charAt(Math.floor(Math.random() * chars.length));
  }
  return result;
}

const toggleGroupItemClasses =
	"flex  w-30 py-2 items-center justify-center leading-4 text-mauve11 first:rounded-l last:rounded-r hover:bg-violet3 focus:z-10 focus:outline-none data-[state=on]:bg-violet6 data-[state=on]:bg-border";

export function PasswordForm({ onSave, editEntry, onCancelEdit, defaultType = 'pwd' }: PasswordFormProps) {
  const [type, setType] = useState(defaultType);
  const [service, setService] = useState(editEntry?.service ?? "");
  const [username, setUsername] = useState(editEntry?.username ?? "");
  const [password, setPassword] = useState(editEntry?.password ?? "");
  const [minLength, setMinLength] = useState(editEntry?.ruleLimitsMin || 12);
  const [maxLength, setMaxLength] = useState(editEntry?.ruleLimitsMax || 20);
  const [uppercase, setUppercase] = useState(editEntry?.ruleWhitelist?.includes('A-Z') || !editEntry);
  const [lowercase, setLowercase] = useState(editEntry?.ruleWhitelist?.includes('a-z') || !editEntry);
  const [numbers, setNumbers] = useState(editEntry?.ruleWhitelist?.includes('0-9') || !editEntry);
  const [symbols, setSymbols] = useState(editEntry?.ruleWhitelist?.includes('SYM') || !editEntry);

  const [title, setTitle] = useState(editEntry?.title ?? "");
  const [contents, setContents] = useState(editEntry?.contents ?? "");

  const [number, setNumber] = useState(editEntry?.number ?? "");
  const [name, setName] = useState(editEntry?.name ?? "");
  const [exp, setExp] = useState(editEntry?.exp ?? "");
  const [cvc, setCVC] = useState(editEntry?.cvc ?? "");
  const [pin, setPIN] = useState(editEntry?.pin ?? "");
  const [totpCode, setTotpCode] = useState(editEntry?.totpCode ?? "");
  const [totpScanStarted, setTotpScanStarted] = useState(false);
  const videoRef = useRef(null);


const protoSchema = `
  syntax = "proto3";
  message MigrationPayload {
    message OtpParameters {
      bytes secret = 1;
      string name = 2;
      string issuer = 3;
    }
    repeated OtpParameters otp_parameters = 1;
  }
`;

const extractBase32Secrets = async (migrationUri) => {
  const url = new URL(migrationUri);
  const dataParam = url.searchParams.get('data');
  if (!dataParam) throw new Error('Параметр data не найден');

  const bytes = Buffer.from(dataParam, 'base64');
  const root = protobuf.parse(protoSchema).root;
  const MigrationPayload = root.lookupType('MigrationPayload');

  const message = MigrationPayload.decode(bytes);
  const payload = MigrationPayload.toObject(message, { bytes: Uint8Array });

  return (payload.otpParameters || []).map((item) => ({
    name: item.name || '',
    issuer: item.issuer || '',
    secretBase32: base32.encode(item.secret).replace(/=+$/, ''),
  }));
}


  useEffect(() => {
      setContents(editEntry && editEntry.contents ? editEntry.contents : '');

  }, [editEntry]);
  const handleGenerate = () => {
    const actualMin = Math.max(4, Math.min(minLength, maxLength));
    const actualMax = Math.max(actualMin, maxLength);
    const len = Math.floor(Math.random() * (actualMax - actualMin + 1)) + actualMin;
    setPassword(generatePassword({ length: len, uppercase, lowercase, numbers, symbols }));
  };

  const handleSubmit = () => {
    if (type === 'note') {
      onSave({ type: 'note', title: title.trim(), contents: contents.trim() });
      if (!editEntry) {
        setTitle("");
        setContents("");
      }

    } else if (type === 'card') {
      onSave({ type: 'card', title: title.trim(), number, name, exp, pin, cvc });
    } else if (type === 'pwd') {

      if (!service.trim() || !username.trim()) return;
      let ruleWhitelist = "";
      if(uppercase) {
        ruleWhitelist += 'A-Z';
      }
      if(lowercase) {
        ruleWhitelist += 'a-z';
      }
      if(numbers) {
        ruleWhitelist += '0-9';
      }
      if(symbols) {
        ruleWhitelist += 'SYM';
      }
      const ruleLimitsMin = minLength;
      const ruleLimitsMax = maxLength;
      onSave({ type: 'pwd', service: service.trim(), username: username.trim(), password, ruleWhitelist, ruleLimitsMin, ruleLimitsMax, totpCode });
      if (!editEntry) {
        setService("");
        setUsername("");
        setPassword("");
      }
    }
  };

  const scanBarcode = async () => {
    
    setTotpScanStarted(true);
    setTimeout(async () => {

      if (!('BarcodeDetector' in globalThis)) {
        window.result.textContent = 'BarcodeDetector is not supported in this browser.';
        return;
      }

      const supportedFormats = await BarcodeDetector.getSupportedFormats();
      const detector = new BarcodeDetector({ formats: supportedFormats });

      const stream = await navigator.mediaDevices.getUserMedia({
        video: { facingMode: { ideal: 'environment' } },
        audio: false,
      });
      const videoEl = videoRef.current;
      if (videoEl && stream) {
        videoEl.srcObject = stream;
      }
      if(!videoEl)
        return;
      await videoEl.play();

      async function scanFrame() {
      if(!videoEl)
        return;
        if (videoEl.readyState === videoEl.HAVE_ENOUGH_DATA) {
          try {
            const barcodes = await detector.detect(videoEl);
            if (barcodes.length > 0) {
              setTotpScanStarted(false);
              // window.result.textContent = 
              barcodes
                .map(async (b) => {
                  const parsed = await extractBase32Secrets(b.rawValue);
                    setTotpCode(parsed[0].secretBase32);
                }) //.replace("otpauth-migration://offline?data=")
                .join('\n');
            }
          } catch (err) {
            console.error('Detection error:', err);
          }
        }
        requestAnimationFrame(scanFrame);
      }

      requestAnimationFrame(scanFrame);
    }, 500)

  };

  const isEditing = !!editEntry;

  const inputCls =
    "w-full rounded-md px-3 py-2 transition-colors focus:outline-none text-[var(--pm-text)] placeholder-[var(--pm-text-placeholder)]";
  const inputStyle = {
    backgroundColor: "var(--pm-bg-input)",
    borderWidth: 1,
    borderStyle: "solid" as const,
    borderColor: "var(--pm-border)",
  };
  const focusStyle = "var(--pm-accent)";

  const action = useMemo(() =>{
    return isEditing ? 'Edit' : 'Create New';
  }, [isEditing]);
  const label = useMemo(() =>{
    return `${action} ${type === 'card' ? 'Credit card' :(type === 'note' ? 'Note': 'Password')}`;
  }, [type,action]);
  return (
    <div
      className="absolute size-full xl:static"
      style={{
      }}
    >
      <div 
      className="rounded-lg p-6 " style={{
        backgroundColor: "var(--pm-bg-card)",
        border: "1px solid var(--pm-border)",}}>
      <div className="relative flex items-center justify-between mb-6">
        <h2 style={{ color: "var(--pm-text)" }}>
          { label}
        </h2>
        {/* {isEditing && onCancelEdit && (
          <button
            onClick={onCancelEdit}
            className="transition-colors px-3 py-1 rounded"
            style={{
              color: "var(--pm-text-muted)",
              border: "1px solid var(--pm-border)",
            }}
          >
            Cancel
          </button>
        )} */}
        <X className="absolute top-0 right-0 pointer"
            onClick={onCancelEdit} size={24} />
      </div>

      {!isEditing && <div  className=" mb-4">
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Type
            </label>
            		<RadioGroup.Root
			className="flex gap-2.5"
			defaultValue="pwd"
			aria-label="View density"
        value={type}
        onValueChange={(value) => setType(value)}
		>
			<div className="flex items-center">
				<RadioGroup.Item
					className="size-[25px] cursor-default rounded-full bg-white outline-none"
					value="pwd"
            style={{
              border: "1px solid var(--pm-border)",
            }}

					id="r1"
				>
					<RadioGroup.Indicator className="relative flex size-full items-center justify-center after:block after:size-[11px] after:rounded-full after:bg-black" />
				</RadioGroup.Item>
				<label
					className="pl-[15px] text-[15px] leading-none "
					htmlFor="r1"
				>
					Password
				</label>
			</div>
			<div className="flex items-center">
				
				<RadioGroup.Item
					className="size-[25px] cursor-default rounded-full bg-white outline-none"
					value="card"
            style={{
              border: "1px solid var(--pm-border)",
            }}
					id="r2"
				>
					<RadioGroup.Indicator className="relative flex size-full items-center justify-center after:block after:size-[11px] after:rounded-full after:bg-black" />
				</RadioGroup.Item>
				<label
					className="pl-[15px] text-[15px] leading-none "
					htmlFor="r2"
				>
					Card
				</label>
			</div>
			<div className="flex items-center">
				
				<RadioGroup.Item
					className="size-[25px] cursor-default rounded-full bg-white outline-none"
					value="note"
            style={{
              border: "1px solid var(--pm-border)",
            }}
					id="r3"
				>
					<RadioGroup.Indicator className="relative flex size-full items-center justify-center after:block after:size-[11px] after:rounded-full after:bg-black" />
				</RadioGroup.Item>
				<label
					className="pl-[15px] text-[15px] leading-none "
					htmlFor="r3"
				>
					Note
				</label>
			</div></RadioGroup.Root>
            </div>}
      {type === 'pwd' && <>
        <div className="grid grid-cols-1 md:grid-cols-1 gap-4 mb-6">
          <div>
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Service Name
            </label>
            <input
              type="text"
              value={service}
              onChange={(e) => setService(e.target.value)}
              placeholder="e.g. GitHub, Google, Netflix"
              className={inputCls}
              style={inputStyle}
              onFocus={(e) => (e.target.style.borderColor = focusStyle)}
              onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}
            />
          </div>
          <div>
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Username / Email
            </label>
            <input
              type="text"
              value={username}
              onChange={(e) => setUsername(e.target.value)}
              placeholder="user@example.com"
              className={inputCls}
              style={inputStyle}
              onFocus={(e) => (e.target.style.borderColor = focusStyle)}
              onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}
            />
          </div>
          <div>
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Password
            </label>
            <div className="flex gap-2">
              <input
                type="text"
                value={password}
                onChange={(e) => setPassword(e.target.value)}
                placeholder="Enter or generate a password"
                className={`flex-1 rounded-md px-3 py-2 transition-colors focus:outline-none font-mono text-[var(--pm-text)] placeholder-[var(--pm-text-placeholder)]`}
                style={inputStyle}
                onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}
              />
              <button
                onClick={handleGenerate}
                className="px-3 py-2 rounded-md transition-colors flex items-center gap-1.5"
                style={{
                  backgroundColor: "var(--pm-bg-badge)",
                  color: "var(--pm-accent-fg)",
                }}
                title="Generate password"
              >
                <RefreshCw size={16} />
              </button>
            </div>
          </div>
        </div>

        {/* Generation Rules */}
        <div
          className="rounded-md p-4 mb-6"
          style={{
            backgroundColor: "var(--pm-bg-input)",
            border: "1px solid var(--pm-border)",
          }}
        >
          <h3 className="mb-3 text-[13px]" style={{ color: "var(--pm-text-muted)" }}>
            Password Generation Rules
          </h3>
          <div className="flex flex-wrap items-center gap-x-6 gap-y-3">
            <div className="flex items-center gap-2">
              <label className="text-[13px]" style={{ color: "var(--pm-text-dim)" }}>
                Min Length:
              </label>
              <input
                type="number"
                min={4}
                max={64}
                value={minLength}
                onChange={(e) => setMinLength(Math.min(Number(e.target.value), maxLength))}
                className="w-16 rounded px-2 py-1 text-center focus:outline-none transition-colors"
                style={{
                  backgroundColor: "var(--pm-bg-card)",
                  border: "1px solid var(--pm-border)",
                  color: "var(--pm-text)",
                }}
                onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}
              />
            </div>
            <div className="flex items-center gap-2">
              <label className="text-[13px]" style={{ color: "var(--pm-text-dim)" }}>
                Max Length:
              </label>
              <input
                type="number"
                min={4}
                max={64}
                value={maxLength}
                onChange={(e) => setMaxLength(Math.max(Number(e.target.value), minLength))}
                className="w-16 rounded px-2 py-1 text-center focus:outline-none transition-colors"
                style={{
                  backgroundColor: "var(--pm-bg-card)",
                  border: "1px solid var(--pm-border)",
                  color: "var(--pm-text)",
                }}
                onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}
              />
            </div>
            {[
              { label: "A-Z", checked: uppercase, set: (val) => {
                if(!val && !lowercase && !numbers && !symbols){
                  return;
                }
                setUppercase(val);
              } },
              { label: "a-z", checked: lowercase, set: (val) => {
                if(!val && !uppercase && !numbers && !symbols){
                  return;
                }
                setLowercase(val);
              }  },
              { label: "0-9", checked: numbers, set: (val) => {
                if(!val && !lowercase && !uppercase && !symbols){
                  return;
                }
                setNumbers(val);
              }  },
              { label: "!@#", checked: symbols, set: (val) => {
                if(!val && !lowercase && !numbers && !uppercase){
                  return;
                }
                setSymbols(val);
              }  },
            ].map((opt) => (
              <label
                key={opt.label}
                className="flex items-center gap-2 cursor-pointer select-none"
              >
                <input
                  type="checkbox"
                  checked={opt.checked}
                  onChange={(e) => opt.set(e.target.checked)}
                  className="accent-[#FACC15] w-4 h-4"
                />
                <span className="text-[13px] font-mono" style={{ color: "var(--pm-text-dim)" }}>
                  {opt.label}
                </span>
              </label>
            ))}
            <input
                type="text"
                value={totpCode}
                placeholder="2FA TOTP Code"
                onChange={(e) => setTotpCode(e.target.value)}
                className="w-64 rounded px-2 py-1 text-left focus:outline-none transition-colors"
                style={{
                  backgroundColor: "var(--pm-bg-card)",
                  border: "1px solid var(--pm-border)",
                  color: "var(--pm-text)",
                }}
                onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}
              />
          </div>
        </div></>
      }

      {type === 'card' && 
      <>
        <div className="grid grid-cols-1 md:grid-cols-1 gap-4 mb-6">
          <div>
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
             Title
            </label>
            <input
              type="text"
              placeholder="My bank card"
              className={inputCls}
              style={inputStyle}
              value={title}
              onChange={(e) => setTitle(e.target.value)}
              onFocus={(e) => (e.target.style.borderColor = focusStyle)}
              onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/></div><div>

            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Card number
            </label>
            <input
              type="text"
              placeholder="0000 0000 0000 0000"
              className={inputCls}
              style={inputStyle}
              value={number}
              onChange={(e) => {
                    // Remove all non-digits
                const clearValue = e.target.value.replace(/\D/g, '');
                
                // Limit to 16 digits
                const limitedValue = clearValue.substring(0, 16);
                
                // Add space after every 4 digits
                const formattedValue = limitedValue.replace(/(\d{4})(?=\d)/g, '$1 ');
                
                setNumber(formattedValue)
              }}
              onFocus={(e) => (e.target.style.borderColor = focusStyle)}
              onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/>

            
            <div className="grid grid-cols-2 md:grid-cols-2 gap-4 mb-6">
              <div>
                <label
                  className="block mb-1.5 text-[13px]"
                  style={{ color: "var(--pm-text-muted)" }}
                >
                  Exp date
                </label>
                <input
                  type="text"
                  placeholder="xx/xx"
                  className={inputCls}
                  style={inputStyle}
              value={exp}
              onChange={(e) => {

                    // Remove all non-digits
                const clearValue = e.target.value.replace(/\D/g, '');
                
                // Limit to 16 digits
                const limitedValue = clearValue.substring(0, 4);
                // Add space after every 4 digits
                const formattedValue = limitedValue.replace(/(\d{2})(?=\d)/g, '$1/');
                
                setExp(formattedValue)
              }}
                  onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                  onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/>
              </div>
              <div>
                <label
                  className="block mb-1.5 text-[13px]"
                  style={{ color: "var(--pm-text-muted)" }}
                >
                  CVC/CVV
                </label>
                <input
                  type="text"
                  placeholder="xxx"
                  className={inputCls}
                  style={inputStyle}
              value={cvc}
              onChange={(e) => {

                    // Remove all non-digits
                const clearValue = e.target.value.replace(/\D/g, '');
                
                // Limit to 16 digits
                const limitedValue = clearValue.substring(0, 3);
                
                setCVC(limitedValue)
              }}
                  onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                  onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/>
              </div>
            </div><div className="grid grid-cols-2 md:grid-cols-2 gap-4 mb-6">
            <div><label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Holder name
            </label>  
            <input
              type="text"
              placeholder="John Dow"
              className={inputCls}
              style={inputStyle}
              value={name}
              onChange={(e) => setName(e.target.value)}
              onFocus={(e) => (e.target.style.borderColor = focusStyle)}
              onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/> 
                           </div>
                           <div>
                <label
                  className="block mb-1.5 text-[13px]"
                  style={{ color: "var(--pm-text-muted)" }}
                >
                  PIN
                </label>
                <input
                  type="text"
                  placeholder="xxxx"
                  className={inputCls}
                  style={inputStyle}
              value={pin}
              onChange={(e) => {

                    // Remove all non-digits
                const clearValue = e.target.value.replace(/\D/g, '');
                
                // Limit to 16 digits
                const limitedValue = clearValue.substring(0, 4);
                
                setPIN(limitedValue)
              }}
                  onFocus={(e) => (e.target.style.borderColor = focusStyle)}
                  onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/>
              </div>
            </div>
          </div>
        </div>
      </>}
      {type === 'note' && <>
        <div className="grid grid-cols-1 md:grid-cols-1 gap-4 mb-6">
          <div>
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
             Title
            </label>
            <input
              type="text"
              placeholder="e.g. GitHub, Google, Netflix"
              className={inputCls}
              style={inputStyle}
              value={title}
              onChange={(e) => setTitle(e.target.value)}
              onFocus={(e) => (e.target.style.borderColor = focusStyle)}
              onBlur={(e) => (e.target.style.borderColor = "var(--pm-border)")}/></div><div>
            <label
              className="block mb-1.5 text-[13px]"
              style={{ color: "var(--pm-text-muted)" }}
            >
              Note
            </label><Textarea 
              value={contents}
              onChange={(e) =>  setContents(e.target.value)}/></div></div></>}
     <div className="flex gap-4"><button
        onClick={handleSubmit}
        disabled={(type === 'pwd' && (!service.trim() || !username.trim())) || (type === 'note' && (!title.trim() || !contents.trim())) }
        className="disabled:opacity-40 disabled:cursor-not-allowed px-6 py-2.5 rounded-md transition-colors flex items-center gap-2"
        style={{
          backgroundColor: "var(--pm-accent)",
          color: "var(--pm-accent-text)",
        }}
      >
        {isEditing ? <Save size={16} /> : <Plus size={16} />}
        {isEditing ? "Save" : "Create"}


      </button>

                    <button
                      onClick={() => scanBarcode()}
                      className="transition-colors p-1.5 rounded hover:text-red-400"
                      style={{ color: "var(--pm-text-dim)" }}
        className="disabled:opacity-40 disabled:cursor-not-allowed px-6 py-2.5 rounded-md transition-colors flex items-center gap-2"
        style={{
          backgroundColor: "var(--pm-accent)",
          color: "var(--pm-accent-text)",
        }}
                      title="2fa"
                    >
                      <QrCode size={16} /> Scan 2FA TOTP QR
                    </button></div>
      {totpScanStarted && <><video id="camera" ref={videoRef} autoPlay playsInline muted></video>
      <pre id="result"></pre></>}
    </div></div>
  );
}