module expr(input a,b, output y0,y1,y2,y3);
wire t0,t1,t2;
assign t0 = a & 1;
assign t1 = a & 0;
assign t2 = !(0 | b);
assign y0 = t0;
assign y1 = t1;
assign y2 = t2;
assign y3 = (a & 1) | (a & 0);
endmodule

