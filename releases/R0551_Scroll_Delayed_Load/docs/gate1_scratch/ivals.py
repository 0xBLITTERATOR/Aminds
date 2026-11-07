import sys
def ivals(s,bit=1):
    out=[];i=0
    while i<len(s):
        if int(s[i],16)&bit:
            j=i
            while j<len(s) and int(s[j],16)&bit: j+=1
            out.append((i,j)); i=j
        else: i+=1
    return out
if __name__=='__main__':
    print(ivals(sys.stdin.read().strip()))
