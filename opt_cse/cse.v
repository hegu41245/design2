module cse(input a,b,c,d, output y1,y2);
assign y1 = (a & b) | (a & b & c);
assign y2 = (a & b) | (a & b & d);
endmodule

