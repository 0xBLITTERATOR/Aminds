import re,subprocess,sys
def funcs(elf):
    out=subprocess.run(["aarch64-none-elf-objdump","-d","--no-show-raw-insn",elf],capture_output=True,text=True).stdout
    d={};cur=None
    for l in out.split("\n"):
        m=re.match(r"^[0-9a-f]+ <(.+)>:$",l)
        if m: cur=m.group(1); d[cur]=[]; continue
        m=re.match(r"^\s*[0-9a-f]+:\t(.*)$",l)
        if m and cur:
            t=m.group(1)
            t=re.sub(r"<[^>]*>","<>",t)
            t=re.sub(r"\b[0-9a-f]{5,6}\b","ADDR",t)      # branch targets / literal addresses
            t=re.sub(r"\s*//.*$","",t)
            t=re.sub(r"#-?0x[0-9a-f]+","#X",t)
            d[cur].append(re.sub(r"\s+"," ",t).strip())
    return d
a=funcs(sys.argv[1]); b=funcs(sys.argv[2])
print(len(a),len(b),"symbols; only in A:",sorted(set(a)-set(b))[:5],"only in B:",sorted(set(b)-set(a))[:5])
diff=[k for k in a if k in b and a[k]!=b[k]]
print("functions whose masked instruction streams differ:",len(diff))
for k in diff[:40]:
    x,y=a[k],b[k]
    # classify: only differ in decimal immediates?
    nx=[re.sub(r"#-?[0-9]+","#N",i) for i in x]; ny=[re.sub(r"#-?[0-9]+","#N",i) for i in y]
    print(" ",k,len(x),len(y),"same-modulo-immediates" if nx==ny else "DIFFERENT")
