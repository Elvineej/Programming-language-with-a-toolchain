# elya fmt: spaces and indents made regular, lines left as they are; never a program with other words.
cat > a.elya <<'X'
import   elya/fail/{IO}


// what a shape is
type Shape{Circle(Float),Rect( Float,Float ) , Nothing}


fn area( s:Shape )->Float{
match s{
Circle(r)->3.0*.r*.r // round
    Rect(w,h)->w*.h
  Nothing -> -1.0 +. 1.0
      }
}
fn pick(n:Int)->Int{if n<0{-n}else{n - -1}}
fn long(a:Int,
b:Int)->Int{
a+
b
}
pub fn main(){let x=1 let y = !True&&x==1
io.println("a  b"<>int.to_string(long(x,
2)))/* a remark */
handle{Unit}with{return(x)->x}
}



X
"$ELYA" fmt --check a.elya; echo "status $?"
"$ELYA" fmt a.elya; echo "status $?"
cat a.elya
"$ELYA" fmt a.elya; echo "status $?"
"$ELYA" check a.elya > /dev/null 2>&1; echo "check $?"
mkdir -p d/.no d/e; cp a.elya d/e/ok.elya; printf 'fn (' > d/bad.elya; printf 'fn(' > d/.no/x.elya; printf 'const  a=1\r\nconst b  = "x\r\ny"\r\n' > d/win.elya
"$ELYA" fmt d; echo "status $?"
od -c d/win.elya | head -4
cat d/bad.elya; echo
printf 'fn f( ){1}' | "$ELYA" fmt -; echo "status $?"
"$ELYA" fmt none.elya; echo "status $?"
"$ELYA" fmt --hard; echo "status $?"
